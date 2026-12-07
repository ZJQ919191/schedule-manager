// 通过 GitHub REST API 推送代码（绕过被墙的 github.com git 协议）
// 只使用 api.github.com，需要 token 具有 repo 权限

const fs = require('node:fs');
const path = require('node:path');
const { execSync } = require('node:child_process');
const https = require('node:https');

const ROOT = path.resolve(__dirname, '..');
const OWNER = 'ZJQ919191';
const REPO = 'schedule-manager';
const BRANCH = 'master';

// ---------- 读取 token ----------
const remoteUrl = execSync('git remote get-url origin', { cwd: ROOT }).toString().trim();
const m = remoteUrl.match(/^https:\/\/([^:]+):([^@]+)@github\.com\/(.+)$/);
if (!m) { console.error('无法从 remote 解析 token'); process.exit(1); }
const TOKEN = m[2];

// ---------- 要推送的文件（排除 third_party，体积大且是第三方） ----------
const EXCLUDE_PREFIX = ['third_party/', 'build/', 'submit/', '.git/'];

function walk(dir, base, out) {
  for (const ent of fs.readdirSync(dir, { withFileTypes: true })) {
    const abs = path.join(dir, ent.name);
    const rel = base ? base + '/' + ent.name : ent.name;
    if (EXCLUDE_PREFIX.some(p => (rel + '/').startsWith(p))) continue;
    if (ent.name === '.git' || ent.name === 'node_modules') continue;
    if (ent.isDirectory()) walk(abs, rel, out);
    else out.push({ rel, abs });
  }
}

const files = [];
walk(ROOT, '', files);

// 排除运行时数据与构建产物
const SKIP_NAMES = ['schedule_data.json', 'focus_data.json', 'imgui.ini'];
const selected = files.filter(f => !SKIP_NAMES.includes(path.basename(f.rel))
  && !/\.(exe|obj|o|a|pdb)$/i.test(f.rel));

console.log(`待推送 ${selected.length} 个文件`);

// ---------- HTTP 封装 ----------
function api(method, endpoint, body) {
  return new Promise((resolve, reject) => {
    const data = body ? JSON.stringify(body) : null;
    const req = https.request({
      host: 'api.github.com',
      path: endpoint,
      method,
      timeout: 120000,
      headers: {
        'Authorization': 'Bearer ' + TOKEN,
        'Accept': 'application/vnd.github+json',
        'X-GitHub-Api-Version': '2022-11-28',
        'User-Agent': 'dsh-push',
        'Content-Type': 'application/json',
        ...(data ? { 'Content-Length': Buffer.byteLength(data) } : {}),
      },
    }, (res) => {
      let buf = '';
      res.setEncoding('utf8');
      res.on('data', c => { buf += c; });
      res.on('end', () => {
        let parsed;
        try { parsed = buf ? JSON.parse(buf) : {}; } catch { parsed = { raw: buf }; }
        if (res.statusCode >= 200 && res.statusCode < 300) resolve(parsed);
        else reject(new Error(`${method} ${endpoint} -> ${res.statusCode}: ${(parsed.message || buf).slice(0, 300)}`));
      });
    });
    req.on('timeout', () => { req.destroy(new Error('timeout')); });
    req.on('error', reject);
    if (data) req.write(data);
    req.end();
  });
}

function isBinary(buf) {
  if (buf.length === 0) return false;
  const n = Math.min(buf.length, 8000);
  for (let i = 0; i < n; i++) if (buf[i] === 0) return true;
  return false;
}

(async () => {
  try {
    // 0) 确保仓库已初始化（空仓库不能直接建 blob/tree）
    let branch = BRANCH;
    try {
      const info = await api('GET', `/repos/${OWNER}/${REPO}`);
      branch = info.default_branch || BRANCH;
    } catch {}
    console.log('仓库默认分支: ' + branch);

    let baseCommitSha = null, baseTreeSha = null;
    try {
      const ref = await api('GET', `/repos/${OWNER}/${REPO}/git/ref/heads/${branch}`);
      baseCommitSha = ref.object.sha;
      const c = await api('GET', `/repos/${OWNER}/${REPO}/git/commits/${baseCommitSha}`);
      baseTreeSha = c.tree.sha;
      console.log('仓库已有提交，基于 ' + baseCommitSha.slice(0, 7));
    } catch (e) {
      console.log('仓库为空，先用 Contents API 初始化 ...');
      await api('PUT', `/repos/${OWNER}/${REPO}/contents/.init`, {
        message: '初始化仓库',
        content: Buffer.from('init\n').toString('base64'),
      });
      const ref = await api('GET', `/repos/${OWNER}/${REPO}/git/ref/heads/${branch}`);
      baseCommitSha = ref.object.sha;
      const c = await api('GET', `/repos/${OWNER}/${REPO}/git/commits/${baseCommitSha}`);
      baseTreeSha = c.tree.sha;
      console.log('初始化完成，基线提交 ' + baseCommitSha.slice(0, 7));
    }

    // 1) 二进制文件先创建 blob
    const treeEntries = [];
    const binaries = [];

    for (const f of selected) {
      const buf = fs.readFileSync(f.abs);
      if (isBinary(buf)) binaries.push({ ...f, buf });
      else treeEntries.push({ path: f.rel.replace(/\\/g, '/'), mode: '100644', type: 'blob',
                              content: buf.toString('utf8') });
    }

    console.log(`  文本 ${treeEntries.length} 个 / 二进制 ${binaries.length} 个`);

    for (const b of binaries) {
      console.log('  上传二进制: ' + b.rel);
      const r = await api('POST', `/repos/${OWNER}/${REPO}/git/blobs`, {
        content: b.buf.toString('base64'),
        encoding: 'base64',
      });
      treeEntries.push({ path: b.rel.replace(/\\/g, '/'), mode: '100644', type: 'blob', sha: r.sha });
    }

    // 2) 创建 tree（不含 base_tree = 全新树，替换初始占位文件）
    console.log('创建 tree ...');
    const tree = await api('POST', `/repos/${OWNER}/${REPO}/git/trees`, { tree: treeEntries });
    console.log('  tree sha = ' + tree.sha);

    // 3) 创建 commit
    console.log('创建 commit ...');
    const commit = await api('POST', `/repos/${OWNER}/${REPO}/git/commits`, {
      message: '日程管理与遗忘曲线复习排程系统 v1.0\n\n' +
               '- 网页版 index.html（在线演示）\n' +
               '- C++20 + Dear ImGui 桌面版源码 src/\n' +
               '- 作品说明书 docs/\n' +
               '注：third_party 依赖可由 tools/fetch_deps.ps1 获取',
      tree: tree.sha,
      parents: baseCommitSha ? [baseCommitSha] : [],
    });
    console.log('  commit sha = ' + commit.sha);

    // 4) 更新分支引用
    console.log('更新分支 ' + branch + ' ...');
    try {
      await api('PATCH', `/repos/${OWNER}/${REPO}/git/refs/heads/${branch}`, {
        sha: commit.sha, force: true,
      });
    } catch (e) {
      await api('POST', `/repos/${OWNER}/${REPO}/git/refs`, {
        ref: 'refs/heads/' + branch,
        sha: commit.sha,
      });
    }

    // 5) 确保默认分支
    try { await api('PATCH', `/repos/${OWNER}/${REPO}`, { default_branch: branch }); } catch {}

    console.log('\n✅ 推送完成');
    console.log('   仓库: https://github.com/' + OWNER + '/' + REPO);
  } catch (e) {
    console.error('\n❌ 失败: ' + e.message);
    process.exit(1);
  }
})();

// Publish a RealScript release on GitHub with the guide as the release text.
// Usage: node tools/publish-release.mjs [--draft]
import fs from 'fs';
import { execFileSync } from 'child_process';

const repo = 'johioskibidi/realscript';
const draft = process.argv.includes('--draft');
const readme = fs.readFileSync('release/README.md', 'utf8');
const m = readme.match(/#\s*RealScript\s+([0-9]+\.[0-9]+\.[0-9]+)/);
if (!m) { console.error('I could not find the version in release/README.md.'); process.exit(1); }
const version = m[1];
const tag = 'v' + version;
const title = 'RealScript ' + version;
const guide = 'release/RealScript-Guide.md';
const assets = [
  'release/RealScript-Release.zip',
  'release/RealScriptInstaller.exe',
  'release/realscript.exe',
  'release/realscript',
  'release/Realscript.apk',
  'release/RealScript-Guide.md',
  'release/RealOS.iso',
].filter(f => fs.existsSync(f));
const gh = (args) => execFileSync('gh', args, { stdio: 'inherit' });
const git = (args) => execFileSync('git', args, { stdio: 'inherit' });
function tryRun(cmd, args) {
  try { execFileSync(cmd, args, { stdio: 'ignore' }); return true; }
  catch { return false; }
}

// 1. Push the source code to GitHub.
if (!tryRun('git', ['remote', 'get-url', 'origin'])) {
  git(['remote', 'add', 'origin', 'https://github.com/' + repo + '.git']);
}
console.log('Pushing source code to ' + repo + ' ...');
git(['add', '-A']);
if (!tryRun('git', ['diff', '--cached', '--quiet'])) {
  git(['commit', '-m', 'Release ' + version]);
} else {
  console.log('No source changes to commit.');
}
if (!tryRun('git', ['push', 'origin', 'HEAD:main'])) {
  git(['pull', '--rebase', 'origin', 'main']);
  git(['push', 'origin', 'HEAD:main']);
}

// 2. Create or update the release with the guide as the text.
console.log('Publishing ' + title + ' (' + tag + ') to ' + repo);
let exists = true;
try { execFileSync('gh', ['release', 'view', tag, '-R', repo], { stdio: 'ignore' }); }
catch { exists = false; }
if (exists) {
  gh(['release', 'edit', tag, '-R', repo, '--title', title, '--notes-file', guide]);
} else {
  const args = ['release', 'create', tag, '-R', repo, '--title', title, '--notes-file', guide, '--target', 'main'];
  if (draft) args.push('--draft');
  gh(args);
}
gh(['release', 'upload', tag, '-R', repo, '--clobber', ...assets]);
if (draft) gh(['release', 'edit', tag, '-R', repo, '--draft']);
else gh(['release', 'edit', tag, '-R', repo, '--draft=false']);
console.log('Done: https://github.com/' + repo + '/releases/tag/' + tag);

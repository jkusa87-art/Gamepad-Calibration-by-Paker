const assert = require('node:assert/strict');
const fs = require('node:fs');

const workflow = fs.readFileSync('.github/workflows/release.yml', 'utf8');

assert(!workflow.includes("tags: ['v*']"), 'tag push must not start another publication');
for (const required of [
  'refs/heads/wydaj-v*',
  'refs/heads/main',
  '"$main_sha" == "$GITHUB_SHA"',
  '[[ -z "$existing" ]]',
  'gh release download "$tag"',
  'expected-assets.txt',
  'sha256sum -c SHA256SUMS.txt',
  'gh release delete "$tag" --yes --cleanup-tag'
]) {
  assert(workflow.includes(required), `missing release guard: ${required}`);
}

const create = workflow.match(/gh release create[\s\S]*?created=true/);
assert(create, 'draft release block missing');
assert(create[0].includes('dist/GamepadCalibration-Windows.exe'));
assert(create[0].includes('dist/SHA256SUMS.txt'));
assert(!create[0].includes('dist/*'), 'release assets must be explicit');

console.log('Atomic release guards passed');

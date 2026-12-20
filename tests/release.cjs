const assert = require('node:assert/strict');
const fs = require('node:fs');

const workflow = fs.readFileSync('.github/workflows/release.yml', 'utf8');

assert(!workflow.includes("tags: ['v*']"), 'tag push must not start another publication');
for (const required of [
  'refs/heads/wydaj-v*',
  'refs/heads/main',
  '"$main_sha" == "$GITHUB_SHA"',
  '[[ -z "$existing" ]]',
  'releases/$release_id/assets',
  'releases/assets/$asset_id',
  "Accept: application/octet-stream",
  'expected-assets.txt',
  'sha256sum -c SHA256SUMS.txt',
  '--method PATCH',
  '-F draft=false',
  '"$tag_sha" == "$GITHUB_SHA"',
  '--method DELETE "repos/$GITHUB_REPOSITORY/releases/$release_id"'
]) {
  assert(workflow.includes(required), `missing release guard: ${required}`);
}

assert(!workflow.includes('gh release download "$tag"'), 'draft download cannot depend on a tag ref');
const create = workflow.match(/gh release create[\s\S]*?created=true/);
assert(create, 'draft release block missing');
assert(create[0].includes('dist/GamepadCalibration-Windows.exe'));
assert(create[0].includes('dist/SHA256SUMS.txt'));
assert(!create[0].includes('dist/*'), 'release assets must be explicit');

console.log('Atomic draft API release guards passed');

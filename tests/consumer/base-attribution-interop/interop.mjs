import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import { realpathSync } from 'node:fs'
import { relative, isAbsolute } from 'node:path'
import { pathToFileURL } from 'node:url'

const [fixture, checkout, entry, git] = process.argv.slice(2)
const revision = 'bc7121d8daaefdb99dd572cdb6265a2dc21e2a33'
const source = realpathSync(checkout)
const modulePath = realpathSync(entry)
const location = relative(source, modulePath)
assert(location && !isAbsolute(location) && location !== '..' &&
    !location.startsWith('../') && !location.startsWith('..\\'),
    'Ox entry must be inside the supplied checkout')
const gitRead = (...args) => execFileSync(git, ['-C', source, ...args],
    { encoding: 'utf8', timeout: 5000 }).trim()
assert.equal(gitRead('rev-parse', 'HEAD'), revision, 'Unexpected Ox source revision')
assert.equal(gitRead('status', '--porcelain', '--untracked-files=no'), '',
    'Tracked Ox source changes are not permitted')

// The caller supplies an approved built entry; a checkout hash alone does
// not prove that a generated artifact was built from the pinned source.
const reference = await import(pathToFileURL(modulePath).href)
const ox = reference.Attribution ?? reference
assert.equal(typeof ox.toDataSuffix, 'function')
assert.equal(typeof ox.fromData, 'function')
const registry = { chainId: 8453, address: '0xcccccccccccccccccccccccccccccccccccccccc' }
const cases = [
    ['compact', { codes: ['baseapp', 'morpho'] }, 0],
    ['custom', { codes: ['baseapp', 'morpho'], codeRegistry: registry }, 1],
    ['compact-limit', { codes: ['x'.repeat(255)] }, 0],
    ['structured', {
        appCode: 'baseapp', walletCode: 'privy', serviceCodes: ['flashbots', 'titan'],
        registries: { app: registry }, metadata: { source: 'webapp' }
    }, 2],
]
const invoke = (...args) => execFileSync(fixture, args,
    { encoding: 'utf8', timeout: 5000 }).trim()
const prefixed = suffix => '0xdeadbeef' + suffix.slice(2)
for (const [name, value, id] of cases) {
    const sdk = invoke('emit', name)
    const external = ox.toDataSuffix(value)
    assert.match(sdk, /^0x(?:[0-9a-f]{2})+$/)
    assert.match(external, /^0x(?:[0-9a-fA-F]{2})+$/)
    assert.deepEqual(ox.fromData(prefixed(sdk)), { ...value, id },
        name + ': external decoder rejected SDK encoding')
    invoke('check', name, prefixed(external.toLowerCase()))
    if (id !== 2) assert.equal(sdk, external.toLowerCase(), name + ': compact wire mismatch')
    console.log(name + ': SDK -> Ox and Ox -> SDK passed')
}
console.log('Four shared-profile cases, eight directional checks.')

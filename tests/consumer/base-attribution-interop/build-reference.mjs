// Build only the pinned Ox Attribution runtime import closure. No installs.
import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import { existsSync, mkdirSync, readFileSync, readdirSync, realpathSync, writeFileSync } from 'node:fs'
import { dirname, isAbsolute, join, relative, resolve } from 'node:path'
import { pathToFileURL } from 'node:url'

const [checkout, compilerDirectory, mode] = process.argv.slice(2)
assert(mode === undefined || mode === '--verify', 'Expected optional --verify')
const verify = mode === '--verify'
const source = realpathSync(checkout)
const toolchain = realpathSync(compilerDirectory)
const gitRead = (...args) => execFileSync('git', ['-C', source, ...args],
    { encoding: 'utf8', timeout: 10000 }).trim()
assert.equal(gitRead('rev-parse', 'HEAD'), 'bc7121d8daaefdb99dd572cdb6265a2dc21e2a33')
assert.equal(gitRead('status', '--porcelain', '--untracked-files=no'), '')
const lock = JSON.parse(readFileSync(join(toolchain, 'package-lock.json'), 'utf8'))
const compiler = lock.packages['node_modules/typescript']
assert.equal(compiler.version, '5.8.3')
assert.equal(compiler.integrity,
    'sha512-p1diW6TqL9L07nNxvRMM7hMMw4c5XOo/1ibL4aAIGmSAt9slTE1Xgw5KWuof2uTOvCg9BY7ZRi+GaF+7sfgPeQ==')
const ts = (await import(pathToFileURL(join(toolchain, 'node_modules/typescript/lib/typescript.js')).href)).default
assert.equal(ts.version, compiler.version)
const tracked = new Set(gitRead('ls-files', 'src').split('\n'))
const output = join(source, 'interop-dist')
assert.equal(existsSync(output), verify,
    verify ? 'Generated output does not exist' : 'Use a fresh checkout or --verify')
const emitted = new Map()

function visit(path) {
    const name = relative(source, path).replaceAll('\\', '/')
    assert(!isAbsolute(name) && name.startsWith('src/') && tracked.has(name),
        'Runtime import is not a tracked Ox source: ' + name)
    assert.equal(realpathSync(path), path, 'Symlinked runtime source')
    if (emitted.has(name)) return
    const result = ts.transpileModule(readFileSync(path, 'utf8'), {
        fileName: path,
        reportDiagnostics: true,
        compilerOptions: {
            target: ts.ScriptTarget.ES2022,
            module: ts.ModuleKind.ESNext,
            verbatimModuleSyntax: true,
            isolatedModules: true,
            removeComments: true
        }
    })
    const errors = result.diagnostics.filter(d => d.category === ts.DiagnosticCategory.Error)
    assert.equal(errors.length, 0, ts.formatDiagnosticsWithColorAndContext(errors, {
        getCanonicalFileName: name => name,
        getCurrentDirectory: () => source,
        getNewLine: () => '\n'
    }))
    emitted.set(name, result.outputText)
    const ast = ts.createSourceFile(name + '.js', result.outputText,
        ts.ScriptTarget.ES2022, true, ts.ScriptKind.JS)
    assert.equal(ast.parseDiagnostics.length, 0)
    function walk(node) {
        if ((ts.isImportDeclaration(node) || ts.isExportDeclaration(node)) && node.moduleSpecifier) {
            assert(ts.isStringLiteral(node.moduleSpecifier))
            const specifier = node.moduleSpecifier.text
            assert(specifier.startsWith('.') && specifier.endsWith('.js'),
                'Unapproved runtime dependency: ' + specifier)
            visit(resolve(dirname(path), specifier.slice(0, -3) + '.ts'))
        }
        if (ts.isCallExpression(node)) {
            assert(node.expression.kind !== ts.SyntaxKind.ImportKeyword &&
                !(ts.isIdentifier(node.expression) && node.expression.text === 'require'),
                'Unexpected dynamic runtime import')
        }
        ts.forEachChild(node, walk)
    }
    walk(ast)
}

visit(join(source, 'src/erc8021/Attribution.ts'))
for (const [name, content] of emitted) {
    const path = join(output, name.slice(0, -3) + '.js')
    if (verify) {
        assert.equal(realpathSync(path), path, 'Symlinked generated module')
        assert.equal(readFileSync(path, 'utf8'), content, 'Generated module differs: ' + name)
    } else {
        mkdirSync(dirname(path), { recursive: true })
        writeFileSync(path, content, { flag: 'wx' })
    }
    console.log(name)
}
assert.equal(gitRead('status', '--porcelain', '--untracked-files=no'), '')
if (verify) {
    const actual = readdirSync(output, { recursive: true, withFileTypes: true })
    const expected = new Set([...emitted.keys()].map(name => name.slice(0, -3) + '.js'))
    for (const entry of actual) {
        assert(!entry.isSymbolicLink(), 'Unexpected generated symlink')
        if (entry.isDirectory()) continue
        assert(entry.isFile() && expected.delete(relative(output, join(entry.parentPath, entry.name))),
            'Unexpected generated entry: ' + entry.name)
    }
    assert.equal(expected.size, 0, 'Missing generated module')
}
console.log((verify ? 'Verified ' : 'Transpiled ') + emitted.size + ' tracked Ox runtime modules with TypeScript ' + ts.version)

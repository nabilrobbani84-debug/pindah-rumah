// Aturan lint versi web. Ditulis penuh di sini supaya tidak perlu memasang paket tambahan selain ESLint.
const browser = ['window', 'document', 'navigator', 'localStorage', 'sessionStorage', 'performance', 'requestAnimationFrame', 'setTimeout', 'clearTimeout', 'crypto', 'atob', 'btoa', 'console', 'devicePixelRatio', 'innerWidth', 'innerHeight', 'matchMedia', 'addEventListener', 'self', 'Event', 'CustomEvent', 'AudioContext', 'TextDecoder', 'TextEncoder', 'WebAssembly', 'ResizeObserver', 'location', 'Image', 'URL', 'HTMLInputElement', 'PannerNode', 'StereoPannerNode', 'WebSocket', 'globalThis', 'history', 'fetch', 'AbortSignal'];
const node = ['console', 'process', 'URL', 'TextEncoder', 'TextDecoder', 'atob', 'btoa', 'globalThis', 'crypto', 'setTimeout', 'fetch', 'Request', 'Response', 'WebSocket', 'Buffer', 'structuredClone', 'WebAssembly'];
const worker = ['URL', 'TextEncoder', 'TextDecoder', 'crypto', 'atob', 'Request', 'Response', 'WebSocketPair', 'WebAssembly', 'console'];
const names = (list) => Object.fromEntries(list.map((name) => [name, 'readonly']));
const rules = {
  'no-undef': 'error', 'no-unused-vars': ['error', { args: 'after-used', caughtErrors: 'none' }], 'no-redeclare': ['error', { builtinGlobals: false }], 'no-dupe-keys': 'error', 'no-dupe-args': 'error', 'no-duplicate-case': 'error', 'no-dupe-else-if': 'error',
  'no-unreachable': 'error', 'no-const-assign': 'error', 'no-func-assign': 'error', 'no-import-assign': 'error', 'no-self-assign': 'error', 'no-self-compare': 'error', 'no-cond-assign': 'error', 'no-constant-condition': 'error', 'no-fallthrough': 'error',
  'no-unsafe-negation': 'error', 'no-unsafe-finally': 'error', 'no-unsafe-optional-chaining': 'error', 'no-loss-of-precision': 'error', 'no-sparse-arrays': 'error', 'no-empty': 'error', 'no-unused-expressions': ['error', { allowShortCircuit: true, allowTernary: true }],
  'no-var': 'error', 'prefer-const': ['error', { destructuring: 'all' }], 'use-isnan': 'error', 'valid-typeof': 'error', 'eqeqeq': ['error', 'always', { null: 'ignore' }], 'no-eval': 'error', 'no-implied-eval': 'error', 'no-new-func': 'error', 'getter-return': 'error', 'no-setter-return': 'error', 'no-unmodified-loop-condition': 'error',
};
export default [
  { files: ['**/js/*.js'], languageOptions: { ecmaVersion: 2024, sourceType: 'module', globals: names(browser) }, linterOptions: { reportUnusedDisableDirectives: 'error' }, rules },
  { files: ['Server/*.js'], languageOptions: { ecmaVersion: 2024, sourceType: 'module', globals: names(worker) }, linterOptions: { reportUnusedDisableDirectives: 'error' }, rules },
  { files: ['**/*.mjs'], languageOptions: { ecmaVersion: 2024, sourceType: 'module', globals: names(node) }, linterOptions: { reportUnusedDisableDirectives: 'error' }, rules },
];

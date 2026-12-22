# Source provenance

This port uses the engine and patch code from [efthymik/InfeKt-FM1-plugin at 5c80d5e](https://github.com/efthymik/InfeKt-FM1-plugin/tree/5c80d5e81cb6f1bf1aff2b8b1be543f0eca7c931). That project adapted [J0KERPACK's InfeKt-FM1 1.26.0 engine](https://github.com/j0kerpack/InfeKt-FM1/tree/2b777c51f5ad9d3e492b02414d5b18299b7b9b5c/firmware/cleaner/engine) to keep mutable state per synth instance. The bank generator here points at the local factory directory.

CartRack adds a 44.1 kHz Linux ARM64 VST2 build, a 16-voice limit, output soft limiting, host timing, hardware mappings, interactive library, user patch files, tests and an offline WebAssembly audition instrument. The desktop editor and FM-1 application layer are outside this port.

The wrapper and build helpers come from [Open MPC at d4340b7](https://github.com/open-mpc/mpc-vst-plugins/tree/d4340b735928a45df1495158c3c875bf51b01114). This version adds the screen dispatch and lifecycle and makes parameter-change notification flags atomic. The page parser and screen ABI come from the [Sample Plugin SDK at aba372e](https://github.com/keremimo/sample-plugin-sdk/tree/aba372e51204c6dc72d1cca164572175d971e9e9).

CartRack changes prepared December 2026. Keep [component notices](THIRD_PARTY_NOTICES.md) and [factory credits](factory/CREDITS.txt) together with distributions.

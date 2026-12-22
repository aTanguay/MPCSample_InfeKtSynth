# Third-party notices

CartRack InfeKt for MPC Sample is an independent adaptation. The port and the adapted plugin code use AGPL-3.0-only. See [LICENSE](LICENSE). Component licenses and bank permissions are retained below.

| Component | Origin | Terms |
|---|---|---|
| Engine in src/engine | J0KERPACK, [InfeKt-FM1](https://github.com/j0kerpack/InfeKt-FM1) via efthymik | [GPL-3.0-only](LICENSE-GPL-3.0) and [additional permission](LICENSE-ADDITIONAL-PERMISSION.md) |
| Patch parser in src/patch and adapted bank generator in tools | [efthymik/InfeKt-FM1-plugin](https://github.com/efthymik/InfeKt-FM1-plugin) | [AGPL-3.0-only](LICENSE) |
| Factory data in factory, src/patch/factory_data.cpp and compiled instruments | Manuel Schleis, Alan Marcero and Sete | Separate [bank credits and redistribution permission](factory/CREDITS.txt). The software licenses do not cover these banks. |
| VST2 wrapper and tools in mpc | sd88me, [Open MPC](https://github.com/open-mpc/mpc-vst-plugins) | [MIT](mpc/LICENSE) |
| Page parser in sdk and cart/sample_screen.h | Kerem Kilic, Ellic Studio, [Sample Plugin SDK](https://github.com/keremimo/sample-plugin-sdk) | [MIT](sdk/LICENSE) |
| Inter Tight and rasterized glyphs | Inter Tight project authors | [SIL Open Font License 1.1](fonts/OFL.txt) |

See [UPSTREAM.md](UPSTREAM.md) for pinned revisions and changes. The desktop editor, JUCE, VST3 SDK and CLAP extensions are absent from this build.

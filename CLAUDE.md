# PythonExtra+

A version of PythonExtra (MicroPython for CASIO calculators) with more features for the fx-CG 50. The code is mostly in `ports/sh`, shared by three calculators, and `ports/fxcg50`.

## Commits

- Commits are by `lucio-2005 <76704556+lucio-2005@users.noreply.github.com>`, as both author and committer. In a fork, use the identity of the person you're working for instead.
- Don't mention Claude or link to the session in commits, pull requests or code.
- Make separate commits with clear names. Start the name with the part that changes, such as `ports/sh:`.

## Notes

- Build with the fxSDK: `.github/build.sh`, or `make` in `ports/fxcg50`.
- New features are for the fx-CG 50 only. Put them behind `#ifdef FXCG50` or a `MICROPY_` option, so that `ports/fx9860g3` and `ports/fxcp` keep building the same code as the original.
- Keep changes to shared and MicroPython files small, as updates are merged from the original.
- `pe_native_api_t` in `ports/sh/native_api.h` is append-only: compiled modules depend on its layout.

# AAX, signing, and notarization

Cash VST builds VST3 and Standalone on every platform, AU on macOS, and AAX when an Avid AAX SDK path is supplied. AAX binaries are not redistributable until they are signed with Avid's tools.

## Enable AAX locally

1. Join the Avid Audio Developer program and download the AAX SDK.
2. Configure with the SDK root, the directory that contains `Interfaces/` and `Libs/`:

```bash
cmake -B build -DCASH_AAX_SDK_PATH=/path/to/AAX_SDK
cmake --build build --config Release
```

CMake adds the `AAX` format automatically when `CASH_AAX_SDK_PATH` exists. Without that flag, AAX targets are omitted and the rest of the suite still builds.

## Sign AAX for Pro Tools

Pro Tools will not load an unsigned AAX plugin.

1. Obtain an Avid developer signing identity and the `wraptool` signer from Avid.
2. Build the Release AAX target.
3. Sign each `.aaxplugin` bundle:

```bash
wraptool sign --verbose --account <avid-account> --wcguid <product-guid> --keyfile <key> --in CashRack.aaxplugin --out CashRack.aaxplugin
```

Use the same process for each standalone Cash module. Keep the Avid account password and key file out of source control.

## macOS signing and notarization

Maj can ship macOS builds from GitHub Actions without owning a Mac. Distribution outside a local test still needs an Apple Developer ID.

1. Export a Developer ID Application certificate and store it as CI secrets: `MACOS_CERTIFICATE`, `MACOS_CERTIFICATE_PWD`, `MACOS_KEYCHAIN_PWD`, `APPLE_ID`, `APPLE_TEAM_ID`, `APPLE_APP_PASSWORD`.
2. After the universal build, sign each `.vst3`, `.component`, and `.aaxplugin`.
3. Notarize the signed zip with `xcrun notarytool submit --wait`, then staple the ticket.

Until those credentials exist, CI still produces unsigned macOS artifacts that can be tested on a development machine with Gatekeeper overrides.

## Windows

Windows VST3 builds do not require signing to load in most hosts. An optional Authenticode certificate avoids SmartScreen warnings. Store the PFX and password as CI secrets and sign with `signtool` after the Release build.

## GitHub Actions secrets

| Secret | Purpose |
| --- | --- |
| `AAX_SDK_URL` | Optional private URL to a licensed AAX SDK archive |
| `MACOS_CERTIFICATE` | Base64 Developer ID certificate |
| `MACOS_CERTIFICATE_PWD` | Certificate password |
| `APPLE_ID` / `APPLE_TEAM_ID` / `APPLE_APP_PASSWORD` | Notarization |
| `WINDOWS_CERTIFICATE` / `WINDOWS_CERTIFICATE_PWD` | Optional Authenticode |

The workflow builds AAX only when `AAX_SDK_URL` is present. The SDK itself must never be committed to the repository.

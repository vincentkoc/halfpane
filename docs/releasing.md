# Release Halfpane

Pushing a version tag runs every check, then creates the GitHub release with the C files and the MicroPython modules. Go picks up the same tag.

## Make a release

1. Set the version everywhere:

   ```sh
   tools/version.py --set 0.2.0
   ```

2. Describe the changes in `CHANGELOG.md` under `## 0.2.0`.
3. Commit, push, and wait for the checks on `main`.
4. Tag that commit:

   ```sh
   git tag v0.2.0 && git push origin v0.2.0
   ```

A published version can't be replaced in any registry. If something is wrong, release a new one.

## Set up each registry once

Publishing to a registry stays off until you add its variable in **Settings > Secrets and variables > Actions > Variables**. Set each one to `true`.

| Registry | Variable | What it needs |
|---|---|---|
| crates.io | `PUBLISH_CRATES` | Publish the first version yourself with `cargo publish`. Then add this repository as a trusted publisher, with workflow `release.yml` and environment `release` |
| PlatformIO | `PUBLISH_PLATFORMIO` | A token from `pio account token`, saved as the secret `PLATFORMIO_AUTH_TOKEN` in the `release` environment |
| ESP Component Registry | `PUBLISH_ESPRESSIF` | Create the `halfpane` component under your name, then add this repository as a trusted uploader with environment `release` |
| Arduino Library Manager | None | After the first tag, open one pull request that adds this repository to [`arduino/library-registry`](https://github.com/arduino/library-registry). It finds later tags itself |

## MicroPython

Each release has one file per kind of processor. On a board with Wi-Fi:

```python
import mip
mip.install("https://github.com/vincentkoc/halfpane/releases/download/v0.2.0/micropython-xtensawin.json")
```

| Board | File |
|---|---|
| ESP32, ESP32-S2, ESP32-S3 | `micropython-xtensawin.json` |
| Raspberry Pi Pico | `micropython-armv6m.json` |
| Pico 2, STM32F4, nRF52840 | `micropython-armv7emsp.json` |
| ESP32-C3, ESP32-C6 | `micropython-rv32imc.json` |

## Website

The site runs on Cloudflare as static files. The `Website` workflow publishes `site/` when it changes on `main`. It stays off until all of these exist:

- `halfpane.com` as a zone in your Cloudflare account
- The secrets `CLOUDFLARE_API_TOKEN` and `CLOUDFLARE_ACCOUNT_ID` in the `website` environment
- The variable `PUBLISH_SITE`, set to `true`

To publish by hand, sign in with `wrangler login` and run `wrangler deploy`. To send `www.halfpane.com` to the main address, add a redirect rule in Cloudflare.

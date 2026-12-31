# Release Halfpane

One script runs every check, builds the release and publishes it from your computer. It doesn't need GitHub Actions.

## Make a release

1. Set the version everywhere:

   ```sh
   tools/version.py --set 0.2.0
   ```

2. Describe the changes in `CHANGELOG.md` under `## 0.2.0`. Commit and push to `main`.
3. Rehearse. This publishes nothing and leaves the files in `build/release`:

   ```sh
   tools/release.sh v0.2.0
   ```

4. Publish. This tags the commit, pushes the tag and creates the GitHub release. Go picks up the same tag.

   ```sh
   tools/release.sh v0.2.0 --publish
   ```

5. Send it to the registries below.

A published version can't be replaced in any registry. If something is wrong, release a new one.

### What the script needs

- Rust, Go, Node, TinyGo and the GitHub CLI
- `MPY_DIR`, set to a folder with MicroPython 1.26, and the Python packages `pyelftools` and `ar`
- Compilers on your `PATH`: `avr-gcc`, `arm-none-eabi-gcc`, `xtensa-esp32-elf-gcc`, and one for RISC-V such as `riscv64-unknown-elf-gcc`

If one is missing, the script stops and says so.

## Registries

Sign in to each one once. Then run its command after every release.

| Registry | Sign in | Publish |
|---|---|---|
| crates.io | `cargo login` | `cargo publish --locked` |
| PlatformIO | `pio account login` | `pio pkg publish --type library` |
| ESP Component Registry | `compote registry login` | `compote component upload --name halfpane --namespace vincentkoc` |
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

The site runs on Cloudflare as static files. `halfpane.com` must be a zone in your Cloudflare account. Then sign in with `wrangler login` and run:

```sh
wrangler deploy
```

To send `www.halfpane.com` to the main address, add a redirect rule in Cloudflare.

## With GitHub Actions

The repository also has workflows that do all this when you push a version tag. They only run if the account can use GitHub's machines. If the script has already made the release, the workflow leaves it alone. Publishing to each registry stays off until you add its variable, set to `true`:

| Variable | What it needs |
|---|---|
| `PUBLISH_CRATES` | A first version on crates.io, then this repository as a trusted publisher with workflow `release.yml` and environment `release` |
| `PUBLISH_PLATFORMIO` | The secret `PLATFORMIO_AUTH_TOKEN` in the `release` environment |
| `PUBLISH_ESPRESSIF` | The `halfpane` component, with this repository as a trusted uploader and environment `release` |
| `PUBLISH_SITE` | The secrets `CLOUDFLARE_API_TOKEN` and `CLOUDFLARE_ACCOUNT_ID` in the `website` environment |

# Terminal

Terminal is an interactive SSH client for the Tungsten E2 and Palm TX. It supports a single shell over a configured Palm NetLib connection, saved connection profiles, password and Ed25519 authentication, and host-key verification.

## Screenshots

Captured on the Tungsten E2 and Palm TX in CloudpilotEmu using a local OpenSSH test server.

| Connection profile | SSH key manager |
| --- | --- |
| ![Connection form with a saved profile and the Randomness button](docs/screenshots/connection.png) | ![Key manager showing an imported key and a key generated on the Palm](docs/screenshots/ssh-keys.png) |

| Color and UTF-8 in the shell | `top` running in the terminal |
| --- | --- |
| ![SSH shell displaying red text and Unicode line drawing](docs/screenshots/color-terminal.png) | ![BusyBox top displaying the remote process list](docs/screenshots/top.png) |

## Install and connect

1. Download `Terminal.prc` from [GitHub Releases](https://github.com/palmsnipe/palm-terminal/releases) or [build it from source](#build-and-test). Install it with HotSync or from an SD card, then set up the Palm's network connection in Preferences.
2. Enter the host, port, and username, then choose **Connect**. If Terminal needs randomness, draw in the box until the bar fills, lift the stylus, and tap **Use seed** to continue. Subsequent connections reuse the saved generator state automatically.
3. On first contact, compare the `SHA256:` fingerprint with the value obtained through a trusted route, such as `ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub` at the server console. **Copy** puts the full fingerprint on the Palm clipboard. Choose **Trust** if the fingerprints match, then enter your password or private-key passphrase. On relaunch, the last successful profile is ready to connect again.
4. If the server key has changed, verify the replacement through a trusted source. Use **Saved key** in the warning, or select the connection in **Profiles** and open **Host key…**. Use **Forget key** there to clear the old pin, then reconnect and verify the replacement.

### Randomness

You can open **Randomness** at any time from the connection screen. The drawing pad uses raw digitizer readings and the timing of stylus movements, based on PalmTLS. Adding a drawing mixes it into any valid saved seed. The sample buffer is cleared when you finish or cancel.

Stylus entropy is experimental. Draw again before connecting after restoring or cloning Palm state. Existing saved randomness works after an app upgrade. A fresh installation needs supported raw stylus input before its first connection or key operation.

## Using the shell

- Use Graffiti or a keyboard to type in the shell. The five-way navigator sends arrows and Enter. **Ctrl** applies to the next key. **Type** opens the Palm keyboard and a line entry field. **Send** submits the line and Enter.
- Tap **History** to browse scrollback with **Older** and **Newer**. **Back to live** returns to the prompt.
- In **Menu**, use **Copy visible text** to copy the most recent visible lines within the Palm clipboard limit. Copy substitutes `?` for non-ASCII characters. **Paste into line** puts printable ASCII in the editable line and converts line breaks to spaces. Review the line before tapping **Send**.
- Use **Menu → Disconnect** to end the SSH session.

![Shell history with Older, Newer, and Back to live controls](docs/screenshots/scrollback.png)

## SSH keys

- To import, copy an OpenSSH Ed25519 private key to SD. Use **Keys → Import**, enter its SD path and current passphrase, then name it and set the passphrase for the stored copy. A blank import passphrase accepts an unencrypted file. The importer supports the standard `bcrypt`/AES-256-CTR and `bcrypt`/AES-256-GCM forms with up to 128 bcrypt rounds.
- To create a key, use **Keys → Generate**, give it a name, and choose a passphrase. Select the key and use **Export .pub** to write its public key to SD. Add the line from that file to the intended account's `authorized_keys`.
- Select a key and tap **Use** to assign it to the current connection profile. **Use password** switches the profile to SSH password authentication.
- Passphrases are entered with Graffiti or a physical keyboard using printable ASCII. Stored private keys are protected with the OpenSSH AES-256-GCM key format. Keep the original desktop key if you need a backup of an imported identity. A generated identity belongs to this Palm installation.

## Terminal settings

Open **Settings** on the home screen or **Menu → Appearance** in a shell. The three-line preview shows the font, colors, and cursor. Settings apply across connections. **Save** applies them to the current shell and remembers them for later. **Defaults** restores the original choices in the preview.

- Choose a 5×8, 6×10, or 8×13 font. Changing the font updates the number of rows and columns sent to the server.
- Choose a high-contrast preset or set text and background colors individually. Applications can continue to show their own ANSI colors. Choose a block, underline, bar, or hidden cursor, with optional blinking and a custom cursor color.
- Under **Behavior**, choose up to 192 lines of scrollback or turn history off. **Follow output** returns to the live view when new text arrives while you're reading history. **Audible bell** enables the terminal beep, and **Bright ANSI bold** uses the bright palette for bold ANSI colors.

![Terminal settings with a three-line preview and colors](docs/screenshots/settings.png)

## Fullscreen and Palm TX

- Choose **Menu → Fullscreen** to hide the terminal controls and use the whole display. Tap the terminal to restore the controls. The first visit shows a brief exit hint. A line you were editing with **Type** returns with the controls.
- On the TX, use the status bar to open or close the Dynamic Input Area (DIA) or switch between portrait and landscape. Terminal resizes the live SSH session as the available space changes.
- Fullscreen also hides the TX input area and status bar. Tap the terminal to restore the previous input-area state and use the system rotation control again.

| Palm TX with the input area open | Palm TX in landscape fullscreen |
| --- | --- |
| ![Portrait shell above the Palm TX input area](docs/screenshots/tx-input-area.png) | ![Landscape fullscreen shell reporting 32 rows and 80 columns](docs/screenshots/tx-landscape-full.png) |

## Build and test

Install [Palm Toolchain](https://github.com/palmsnipe/palm-toolchain) with a user-supplied Palm OS 5 SDK. The default expects the toolchain checkout next to this project. The build and tests also use Clang, Python 3, Node.js, `patch`, and OpenSSH's `ssh-keygen`.

```sh
make PALM_TOOLCHAIN_ROOT=/path/to/palm-toolchain
make test PALM_TOOLCHAIN_ROOT=/path/to/palm-toolchain
```

`make test` validates the PRC, 68K relocations, and ARM resources. It checks terminal redraws, colors, queued input, stylus input, and seed mixing offline, and checks Ed25519 import, encryption, and generation against desktop OpenSSH. For an additional local test against a disposable OpenSSH test server, run either command with a synthetic test account. The test opens a PTY and transfers enough output to exercise rekeying when the test server uses `RekeyLimit 64K`.

```sh
build/host-test shell 14229 palmtest - terminal-test
build/host-test shell 14229 palmtest /path/to/test_id_ed25519 import-pass
```

See [Tungsten E2 verification](tests/E2.md) for the emulator setup and performance measurements, [Palm TX verification](tests/TX.md) for display and rotation, and [workflow verification](tests/UX.md) for the toolbar, reconnect, and settings.

### Automated builds and releases

GitHub Actions runs `make test` on pushes to `main`, version tags, and manual runs. Before uploading the PRC, it starts a disposable OpenSSH server on loopback and runs the shell harness twice, using a password and then an encrypted Ed25519 key. Each session opens a PTY and streams 100,000 bytes with the server's rekey limit set to 64 KiB. To repeat this step in a disposable Linux build container with `openssh-server` installed, run `bash tests/live-ssh.sh build/host-test` as root.

Each successful build keeps `Terminal.prc` as a workflow artifact for 30 days. The workflow uses the pinned Palm SDK image and a pinned checkout of the Palm toolchain build scripts. The repository needs **Read** access under **Manage Actions access** in the private `palm-toolchain-sdk` package settings.

To create a release, set both `AppVersion` resources in `resources/app.rcp`, push the version commit, and push the matching tag, such as `v0.1.1`. A passing tag build creates a draft release with `Terminal.prc`, the upstream source archives, and SHA-256 checksums. Review the draft before publishing it on GitHub.

## Compatibility

The SSH transport uses `mlkem768x25519-sha256` or `curve25519-sha256`, AES-GCM, and Ed25519 or ECDSA P-256 server host keys. The shell advertises `TERM=xterm`. The bitmap fonts cover Latin text and line drawing, with replacement glyphs for other decoded characters. The ARM module runs wolfSSH with wolfCrypt and libvterm. The app uses the Palm OS APIs for forms, networking, and storage.

## Source and licenses

Terminal is GPL-3.0-or-later. The ARM module contains wolfSSH and wolfCrypt under GPL-compatible terms. The reproducible source pins and checksums are in `tools/dependencies.py`. Keep the upstream sources and notices with redistributions. The `licenses` directory contains the MIT Palm Toolchain starter and libvterm notices, the OpenSSH-derived bcrypt and Blowfish notices, and the public-domain font notice. PalmTLS and PalmPass informed the Palm networking, ARM build, and seed provisioning approaches. The PRC contains its own SSH engine.

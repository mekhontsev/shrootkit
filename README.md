# ShrootKit

Install and configure an ARM64 Linux distribution with [Shroot](https://github.com/mekhontsev/shroot).
Choose a distribution, a console-only system, individual applications or a desktop.
The same installer runs in Termux, on ARM64 Linux, and in the User and Shell
consoles of [MagicDesk](https://github.com/mekhontsev/magicdesk).

## Install

Start in the **host console**, outside the guest. You need Shroot in that console
and `curl` for HTTPS downloads. Standalone Shroot does not require the MagicDesk APK.
An older MagicDesk console without `curl` can use the installer from its matching
MagicDesk release tag instead.

```sh
curl -fL --proto '=https' -o ~/install_linux.sh https://github.com/mekhontsev/shrootkit/releases/latest/download/install_linux.sh &&
    sh ~/install_linux.sh
```

Download the file rather than piping it into a shell: the installer reads your
choices from the terminal. Run `sh ~/install_linux.sh --list` to see the
distributions and graphical profiles offered by this version.

For a small Alpine installation without a desktop:

```sh
sh ~/install_linux.sh --yes --distro alpine --name work --gui none
shroot login work
```

## Resume

Use the same host console and library that installed the distribution.
`shroot --print-library` shows the selected library.

```sh
sh ~/install_linux.sh --name work --resume
```

Resume keeps the installed environment and does not download the image again.
Recipe archives are checked against their SHA-256 before replacing cached files
in `~/downloads` (override with `--downloads DIR`). Run `--help` for DNS,
accounts, packages, GPU and desktop options. For Android display and audio setup,
see [Linux in MagicDesk](https://github.com/mekhontsev/magicdesk/blob/develop/docs/shroot.md).

## Releases and tests

Recipe releases are independent of both Shroot and MagicDesk. Use the latest
release for an interactive install, or replace `latest/download` in the URL
with `download/v1.0.0` to pin that release. Run the recipe tests in a checkout:

```sh
python3 -m unittest discover -s tests
```

The tests exercise the installer and its emitted guest scripts without installing
a distribution. MagicDesk maintains the Android end-to-end distribution matrix.

License: [GPL-3.0-only](LICENSE).

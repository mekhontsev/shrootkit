# ShrootKit

ShrootKit is a collection of installation recipes for [Shroot](https://github.com/mekhontsev/shroot).
Shroot runs the ARM64 Linux environment. ShrootKit selects the image, installs
packages and can set up a desktop. For example, you can install a minimal
Alpine shell or Debian with Xfce, then manage either with the same `shroot` CLI.

## Quick start

Start in the **host console** where you want the environment to live:

- **Termux or ARM64 Linux:** install Shroot [in Termux](https://github.com/mekhontsev/shroot#install-in-termux) or [on Linux](https://github.com/mekhontsev/shroot#install-on-arm64-linux). The installer also uses `curl` for downloads.
- **[MagicDesk](https://github.com/mekhontsev/magicdesk):** choose **Install Linux** in Phone Control Panel to run the wizard, or open a **User** or **Shell** console for the commands below. Each console type has its own Shroot library.

For a new installation, ShrootKit runs `shroot --probe` in the selected
console before downloading the image. The default locale and time zone come
from the host. Use `--locale keep --timezone keep` to retain the guest settings.

```sh
curl -fL --proto '=https' -o ~/shrootkit https://github.com/mekhontsev/shrootkit/releases/latest/download/shrootkit &&
    sh ~/shrootkit
```

The installer asks which distribution and packages to prepare. Download it
before running it so it can read your answers from the terminal.
Use `sh ~/shrootkit --list` to see which desktops each recipe offers.

## Example: Alpine

To skip the prompts, give the installer a name and a profile. This creates a
console-only Alpine environment named `work` and opens a shell in it:

```sh
sh ~/shrootkit --yes --distro alpine --name work --gui none &&
    shroot login work
```

Type `exit` to return to the host. To add Xfce to the same installation:

```sh
sh ~/shrootkit --name work --resume --gui xfce
```

To resume package setup without changing the desktop, run
`sh ~/shrootkit --name work --resume` in the same host console. Check
`shroot --print-library` and `shroot list` if the name isn't found. Resume
keeps the installed base image and DNS settings; omit `--image` and `--dns`.

For package, DNS, account and graphics options, run `sh ~/shrootkit --help`.
For display and audio in MagicDesk, see [Linux in MagicDesk](https://github.com/mekhontsev/magicdesk/blob/develop/docs/shroot.md).

## Graphics profiles

Choose a private Mesa stack with `--gpu turnip` for Adreno (KGSL) or
`--gpu panvk` for Mali (Kbase). Both use Zink for OpenGL over Vulkan.
`--gpu auto` checks access to `/dev/kgsl-3d0` and then `/dev/mali0` inside
the guest. It selects software rendering if neither device is accessible
or the candidate fails Vulkan enumeration. An explicit driver request
instead fails without switching the profile. Download and build errors
are reported in both modes.

Turnip uses upstream Mesa. PanVK uses a [pinned Linux port](https://github.com/lfdevs/mesa-for-android-container/tree/6b21d7dc74f9a04e69988893798819385b6f914c)
of [PanVK for Kbase](https://github.com/zenithblue-oss/panvk-kbase-android).
ShrootKit verifies the source archive and builds it inside the distribution
with LLVM, Clang and the matching SPIR-V translator. The ARM64 build and
driver loading have been checked on Arch; rendering on Mali remains unverified.
Use `--print-mesa-source panvk`, `--print-mesa-options panvk` or
`--print-mesa-patch panvk` to inspect the inputs. Omit the driver for Turnip.

Each profile selects its own GLX provider so programs that search system
libraries first still load the matching Mesa driver. An explicit GLX vendor
override takes precedence.

On Wayland, Turnip prefers DMA-BUF. If the compositor does not offer
`linux-dmabuf` v3 or newer, it can present GPU-rendered frames through
`wl_shm` instead. PanVK on Kbase uses shared-memory presentation by default.

Both hardware profiles build a private VA-API stack for video decoding.
The driver requires a Shroot render node and a compatible host provider.
Selecting a GPU does not guarantee video acceleration. The distribution's
libraries are not overwritten. Use an explicit hardware profile on resume
to install the stack. Mesa and the video libraries have independent build
keys: changing only the decoder does not rebuild Mesa. On FHS systems
`keep` refreshes the installed profile without building new libraries.

In a new graphical session, `SHROOT_RENDER_NODE` identifies Shroot's
queue-capable render node, if present. Its number can vary. With `vainfo` installed,
check the actual VA profiles with:

```sh
vainfo --display drm --device "$SHROOT_RENDER_NODE"
```

Start applications normally. The hardware profile includes libpci for
applications that match DRM render nodes to a PCI device. No browser flags
or launcher changes are installed. Browser builds and codecs differ; check
the active decoder during playback in `chrome://media-internals`.

Zink remains the preferred renderer. A process that cannot initialize
Vulkan can import linear DMA-BUFs through softpipe. Hardware decoding,
rendering and presentation are separate capabilities.

Inspect the bundled driver with `sh shrootkit --print-video-source | tar -tzf -`.
To refresh it from a MagicDesk checkout containing Shroot, run
`python3 tools/video_source.py /path/to/magicdesk` in the ShrootKit repository.
Append `--check` to verify the source snapshot without updating it.

To update an existing environment, replace `work` with its name and run
the command for your GPU:

```sh
sh ~/shrootkit --name work --resume --gpu turnip  # Adreno
sh ~/shrootkit --name work --resume --gpu panvk   # Mali
```

Use `--resume --gpu keep` to refresh the launch profile without changing the
renderer. This reuses the installed private Mesa build. NixOS manages graphics
through its system generations instead. Start a new session to pick up the
profile; running applications keep their loaded libraries.

For a nested Weston desktop, run `sh ~/shrootkit --name work --resume --gui weston --gpu keep`
to refresh the compositor without rebuilding Mesa. On matching Weston packages
the recipe builds the compositor and its X11 window manager together; the
Xwayland server and X11 applications still come from the distribution.

### Flatpak and Snap

Inside the guest, `magicdesk-flatpak-gl` prepares the local Flatpak GL extension.
It keeps a working driver, checking it again when a runtime changes. If a new
driver is needed, it tries the selected Mesa build and then completed SDK builds
of the same recipe. All runtimes sharing the extension must load the driver.
Reusing a verified build does not require its compiler, SDK or source tree.

Only `magicdesk-flatpak-gl --build-sdk` can compile a separate driver, using
the retained sources and a matching installed Flatpak SDK. Run it as the
owner of the Flatpak installation. Desktop startup and Flatpak triggers never
compile Mesa or install an SDK.

For Snap, run `magicdesk-snap-gpu` as guest root with snapd running. It reuses
matching installed or cached content. Creating a new package requires
Bubblewrap and squashfs-tools. Use `--build-only` to prepare the package
without installing it or changing connections.

## Boot system services

A normal `shroot login` starts a shell, not the distribution's services.
To boot an idle environment that has systemd, OpenRC or runit installed,
open a terminal on the host (including Termux):

```sh
shroot login work --user 0:0 --network routed
```

Run `exec shrootkit-init` **inside Linux** as guest root, not Android root.
Shut down from inside the guest with its init system's shutdown command.
Use `--resume` in the host console to update the helper in an existing installation.

On systemd, early `systemd-sysusers` diagnostics go to the console or, for
a session without a terminal, to `/run/systemd-sysusers.log` until shutdown.
Loading kernel modules and crediting the kernel entropy pool belong to the
host. Their services, including `haveged`, are skipped in containers, not
disabled for a native boot.

## Installer front ends

ShrootKit releases use `major.minor.patch`, independently of Shroot,
MagicDesk and the catalog format below.

`sh shrootkit --list-json` reads the recipe catalog without a Shroot installation.
Check `format` (currently `1`) before using the distribution IDs, GUI choices and
new-install defaults. `supportsPackageOptions` covers custom fonts, extra packages
and package-cache settings, not graphics or account creation.

Run `sh shrootkit --events --yes ...` with separate stdout and stderr. Stdout
contains only newline-delimited records; the install log and prompts go to
stderr. A terminal may display both streams together. Stages can repeat or be
skipped; they are not percentages. For example:

```text
@@shrootkit stage packages
@@shrootkit result failed stage=packages status=23 retained=yes resume=yes
```

The last record is `result ok`, `result cancelled` (stopped before installation),
or `result failed` with the original exit status. On failure, `retained=yes`
means the installer identified or published the environment; `no` means this
run did not publish one, and `unknown` means its presence was not established.
Offer `--resume` only for `resume=yes`, not merely because the environment
exists. Require both `result ok` and exit status zero for success. If the
process is killed or the stream is lost, there may be no final record.

## Testing recipes

From a checkout, run:

```sh
python3 -m unittest discover -s tests
```

The tests exercise the installer and the scripts it runs inside the guest,
without installing a distribution.

For live Wayland presentation, run `sh tests/mesa_wayland.sh turnip` or
`sh tests/mesa_wayland.sh panvk` inside the guest with the corresponding
graphics profile active, Weston 14+, `wayland-info`
and `vkcube` with Wayland support. It runs a Vulkan client inside a Zink
desktop whose parent accepts only shared-memory buffers. No Android window
or external monitor is needed.

For frame regression tests, input cancellation, menus, X11 window mapping
and orderly shutdown, see
[nested Weston qualification](tests/nested-weston.md).

License: [GPL-3.0-only](LICENSE).

# Nested Weston qualification

Use a disposable guest and an independent outer Wayland compositor. Test the
generated recipe, not just the distribution's `weston`. In Weston's log check
the path of the loaded backend and XWM module, the renderer, and the path of
the Xwayland server. The latter should be the distribution's executable.

## Frame regression

After building the generated recipe, run inside that guest:

```sh
sh tests/weston_frame.sh /path/to/weston-VERSION /path/to/build
```

This links the test with Weston's actual static libraries and uses its source
assets. It needs the recipe's compiler and development packages, but no display
server or installation of the private prefix. Assertions cover left, middle
and right presses crossing between client and decorations in both directions,
unpaired releases, closing after a cancelled middle-button press, double-click
press/release ownership, and destroying a frame while a button is held.
The allocation wrapper tracks only the outstanding press record.

Run against the unpatched source as an independent negative control. The
crossing and close-button assertions must fail there.

## Cancel and focus

1. Tap the terminal launcher on the nested desktop. Touch the client area of
   the terminal, then cancel the touch sequence in the **parent** compositor.
   On Android, a test Viewer on a dedicated display can receive separate
   `input touchscreen -d ID motionevent DOWN X Y` and `CANCEL X Y` commands.
2. Tap the launcher again. A second terminal must appear. With
   `WAYLAND_DEBUG=1`, check that the first terminal received `wl_touch.cancel`
   and that the new down targeted the panel, not the previous terminal.
3. Repeat down/cancel on the outer decoration's close button. The compositor
   must stay open, and a subsequent tap elsewhere must not activate the button.

## Pointer and menus

1. Open a native Wayland terminal and a Qt X11 application. Check resize
   cursors on both horizontal edges, and actually resize each window.
2. Press each mouse button in the client, move onto the outer compositor's
   decoration, then release. Repeat from decoration to client. No button
   may remain held; the panel must still launch another terminal.
   Drag a resize border outside the entire parent window, release there and
   re-enter. The client must stop resizing. Check the actual parent frame:
   the nested cursor must disappear outside the desktop, including over
   its outer decorations, and reappear on entry.
   Also deliver the last motion and release in a single parent dispatch.
   A native client must receive the new size even if it gets only one
   final `xdg_toplevel.configure`. Changing focus later must not replay it.
3. Open a context menu and move over another window or its border. Movement
   alone need not dismiss a menu. Click the empty desktop: the menu must close,
   its X11 grab must end, and the previous window must lose keyboard focus.
   Click that window again and verify keyboard input. Repeat using touch,
   and with Weston's `focus-animation=dim-layer`.
4. Cancel an Android touch in an X11 client. Check that Xwayland releases
   its emulated pointer button and that subsequent mouse resize still works.

For X11, inspect `_NET_ACTIVE_WINDOW`, `XQueryPointer` button state and
`XFixesGetCursorImage`, as well as the actual windows. A successful
`XGrabPointer`/immediate ungrab is a control for an abandoned client grab;
do not run that probe while deliberately exercising a held button.
Require the client release event, not just a parent `wl_pointer.button`.

Also launch without a custom `--config`, to check the recipe's normal panel
launcher and client lookup through the selected private prefix.

Keep the clients running when testing close. Suspending the launcher with
`Ctrl+Z` can stop its entire foreground job. Check `jobs -l` and resume a
stopped job with `fg` in the launching shell before diagnosing a missed click.

## X11 mapping and teardown

With the recipe's Weston on `PATH`, its libraries on the loader path,
Xwayland and the Xlib development files, run:

```sh
sh tests/weston_placement.sh
```

The client measures the frame offset and checks
explicit positions inside and above the default work area, including a
window too tall to fit. The compositor exits immediately after the client,
while close animations can still own views. The test checks both client
success and clean layer teardown.

Run an X11 client that maps a window, draws once and waits (for example
`xmessage`), and a client with a transient dialog. Check both the X11 tree
and the displayed contents. With protocol tracing, identify each Xwayland
surface via `get_xwayland_surface` and check for `wl_surface.enter` on its ID.
An X11 `MapNotify`, an unrelated surface entering, or a running process
does not establish presentation.

To force the late-association case in a **test build only**, in
`xwl_surface_committed()` in `xwayland/window-manager.c`, replace the
`xsurf->serial == 0` return condition with
`xsurf->serial == 0 || !weston_surface_has_content(xsurf->weston_surface)`.
This delays pairing until the real buffer commit, without introducing a
sleep. A static window must become visible without requiring another draw.
Repeat without the test change on the deliverable.

Close the last nested output while a terminal and an X11 dialog are open.
Require Weston itself to exit normally, not just the Viewer or debugger.
Repeat with the clients closed first as a control.

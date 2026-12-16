# Direct3D 8 headers (Wine)

`d3d8.h`, `d3d8types.h` and `d3d8caps.h` come unchanged from the Wine project,
as shipped in Ubuntu's `mingw-w64-common` package. They are licensed under the
GNU LGPL 2.1 or later (see the notice at the top of each file), which allows
their use in this GPL v3 project.

The port uses them only for the Direct3D 8 type, constant and interface
declarations, so the original `ww3d2` renderer compiles unchanged. The
implementation behind those interfaces is our own (`Code/Platform/src/d3d8_*.cpp`).

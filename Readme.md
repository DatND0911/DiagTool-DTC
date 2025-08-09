## Vector API (MinGW) quick setup

Use the provided PowerShell script to generate a MinGW import library from your Vector DLL and build with Qt MinGW x64:

1) Generate libvxlapi.a

	- Default inputs are based on your paths:
	  - Qt MinGW: `C:\Qt\6.9.1\mingw_64`
	  - Vector bin: `C:\Users\Public\Documents\Vector\XL Driver Library 25.20.14.0\bin`

	Run in PowerShell:

	```powershell
	./scripts/generate_libvxlapi_a.ps1
	```

	On success, `libs/libvxlapi.a` is created.

2) Configure and build with Qt MinGW x64

	```powershell
	$qt = "C:\Qt\6.9.1\mingw_64"
	cmake -S . -B build-mingw -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="$qt"
	cmake --build build-mingw
	```

3) Run

	- Ensure `vxlapi64.dll` (or `vxlapi.dll`) from the Vector bin folder is available in `build-mingw\` or on PATH.
	- Launch the app and click Connect.


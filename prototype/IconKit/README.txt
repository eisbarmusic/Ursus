URSUS    /    PIXEL ART KIT                                      12

Toolbar
  24 x 24 transparent PNG on a 24 x 24 button. Leave 3 pixels clear
  on every edge for an 18 x 18 drawing area. See Affinity.txt.
  Windows draws the bevel, hover border and selection.
  Refer to Buttons.tsv for the function of each named file.

Application and Document
  Each folder contains nine square templates. The number at the end
  of each name is its pixel size. The 16 and 32 sizes are especially
  important for menus, the title bar and Explorer. Simplify small
  sizes individually. Document is for the .urs project format.

Transparency
  Keep the outside transparent (alpha 0). Do not draw a checkerboard.
  Opaque white is real white. Export RGBA PNG at original dimensions.
  Any colors work. For the current interface try dark ink #17293B,
  blue #245A88 and a sparing accent #B14C35 on pale gray buttons.

Use
  Unzip before editing. Keep names and folders intact. Any subset can
  be completed first. Return the PNG folders to the project, or run
  Build-Icons.ps1 in Windows PowerShell. The script uses only .NET,
  skips completely transparent images, and creates an Icons folder
  containing ICO files. It includes all painted sizes per icon.
  Copy the resulting ICO files into the Icons folder beside Ursus-12.exe
  and restart. Remove a toolbar override to use the built-in artwork.
  The app icon also loads at startup. Rebuild Ursus to update embedded
  Explorer icons. No Windows file associations are changed.

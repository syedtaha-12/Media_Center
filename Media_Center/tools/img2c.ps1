# Convert an image to a GIMP-style RGB565 C array (macros, unsigned char, flipped vertically)
param([string]$In, [string]$Out, [string]$Name, [int]$MaxW = 320, [int]$MaxH = 216)
Add-Type -AssemblyName System.Drawing

$src = [System.Drawing.Image]::FromFile($In)
$scale = [Math]::Min($MaxW / $src.Width, $MaxH / $src.Height)
$w = [int][Math]::Round($src.Width * $scale)
$h = [int][Math]::Round($src.Height * $scale)

$bmp = New-Object System.Drawing.Bitmap $w, $h, ([System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g.PixelOffsetMode   = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
$g.DrawImage($src, 0, 0, $w, $h)
$g.Dispose(); $src.Dispose()

$bmp.RotateFlip([System.Drawing.RotateFlipType]::RotateNoneFlipY)   # flip vertically

$rect = New-Object System.Drawing.Rectangle 0, 0, $w, $h
$data = $bmp.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, $bmp.PixelFormat)
$stride = $data.Stride
$raw = New-Object byte[] ($stride * $h)
[System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $raw, 0, $raw.Length)
$bmp.UnlockBits($data); $bmp.Dispose()

$U = $Name.ToUpper()
$sb = New-Object System.Text.StringBuilder
[void]$sb.AppendLine("/* RGB565 image: $Name ($w x $h), flipped vertically for GLCD_Bitmap() */")
[void]$sb.AppendLine("#include `"images.h`"")
[void]$sb.AppendLine("")
[void]$sb.AppendLine("const unsigned char ${Name}_pixel_data[${U}_WIDTH * ${U}_HEIGHT * ${U}_BYTES_PER_PIXEL] = {")
$n = 0
for ($y = 0; $y -lt $h; $y++) {
  $row = $y * $stride
  for ($x = 0; $x -lt $w; $x++) {
    $i = $row + $x * 3                      # bytes are B, G, R
    $r = [int]$raw[$i+2]; $gg = [int]$raw[$i+1]; $b = [int]$raw[$i]
    $p = (($r -shr 3) -shl 11) -bor (($gg -shr 2) -shl 5) -bor ($b -shr 3)
    if ($n % 8 -eq 0) { [void]$sb.Append("  ") }
    [void]$sb.Append(('0x{0:x2},0x{1:x2},' -f ($p -band 0xFF), ($p -shr 8)))   # little endian
    $n++
    if ($n % 8 -eq 0) { [void]$sb.AppendLine("") }
  }
}
if ($n % 8 -ne 0) { [void]$sb.AppendLine("") }
[void]$sb.AppendLine("};")
[System.IO.File]::WriteAllText($Out, $sb.ToString())
"$Name ${w}x${h} -> $Out ($($w*$h*2) bytes)"

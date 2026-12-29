param([Parameter(Mandatory=$true)][string]$Executable)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;
public static class DiskDeflatorIcon {
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    static extern IntPtr BeginUpdateResource(string path, bool deleteExisting);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    static extern bool UpdateResource(IntPtr handle, IntPtr type, IntPtr name, ushort lang, byte[] data, uint length);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    static extern bool EndUpdateResource(IntPtr handle, bool discard);

    public static void Embed(string exe, string icon, byte[] sidebarImage) {
        using (var reader = new BinaryReader(File.OpenRead(icon)))
        using (var group = new MemoryStream())
        using (var writer = new BinaryWriter(group)) {
            ushort reserved = reader.ReadUInt16(), type = reader.ReadUInt16(), count = reader.ReadUInt16();
            if (reserved != 0 || type != 1 || count == 0) throw new InvalidDataException("Invalid ICO header");
            writer.Write(reserved);
            writer.Write(type);
            writer.Write(count);

            IntPtr update = BeginUpdateResource(exe, false);
            if (update == IntPtr.Zero) throw new Win32Exception();
            bool complete = false;
            try {
                for (int i = 1; i <= count; i++) {
                    writer.Write(reader.ReadBytes(8));
                    int length = reader.ReadInt32();
                    uint offset = reader.ReadUInt32();
                    writer.Write(length);
                    writer.Write((ushort)i);
                    long nextEntry = reader.BaseStream.Position;
                    reader.BaseStream.Position = offset;
                    byte[] frame = reader.ReadBytes(length);
                    if (frame.Length != length) throw new EndOfStreamException();
                    reader.BaseStream.Position = nextEntry;
                    if (!UpdateResource(update, (IntPtr)3, (IntPtr)i, 0, frame, (uint)length))
                        throw new Win32Exception();
                }
                byte[] directory = group.ToArray();
                if (!UpdateResource(update, (IntPtr)14, (IntPtr)1, 0, directory, (uint)directory.Length))
                    throw new Win32Exception();
                if (!UpdateResource(update, (IntPtr)10, (IntPtr)101, 0, sidebarImage, (uint)sidebarImage.Length))
                    throw new Win32Exception();
                complete = true;
            } finally {
                if (!EndUpdateResource(update, !complete) && complete) throw new Win32Exception();
            }
        }
    }
}
'@
$source=[Drawing.Image]::FromFile("$PSScriptRoot\art\DiskDeflator.png")
$bitmap=[Drawing.Bitmap]::new(48,48,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
try {
    $graphics=[Drawing.Graphics]::FromImage($bitmap)
    try {
        $graphics.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $graphics.DrawImage($source,0,0,48,48)
    } finally {$graphics.Dispose()}
    $rgba=[byte[]]::new(48*48*4)
    for($y=0;$y -lt 48;$y++){
        for($x=0;$x -lt 48;$x++){
            $color=$bitmap.GetPixel($x,$y)
            $offset=($y*48+$x)*4
            $rgba[$offset]=$color.R
            $rgba[$offset+1]=$color.G
            $rgba[$offset+2]=$color.B
            $rgba[$offset+3]=$color.A
        }
    }
    [DiskDeflatorIcon]::Embed((Resolve-Path -LiteralPath $Executable).Path, "$PSScriptRoot\art\DiskDeflator.ico", $rgba)
} finally {
    $bitmap.Dispose()
    $source.Dispose()
}

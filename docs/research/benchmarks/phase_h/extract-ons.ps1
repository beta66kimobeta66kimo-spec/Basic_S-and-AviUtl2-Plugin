Add-Type -AssemblyName System.IO.Compression.FileSystem;$z=[IO.Compression.ZipFile]::OpenRead((Resolve-Path build_pr120/ons.xlsx));function ReadXmlPart($p){$r=[IO.StreamReader]::new($z.GetEntry("xl/$p.xml").Open());try{[xml]$r.ReadToEnd()}finally{$r.Dispose()}};
try{
    if((Get-FileHash build_pr120/ons.xlsx).Hash -ne 'C4C4446248F4F38C3F9C8B2D0E46E6DC394E1C26F7748D270FC38ACC4B068787'){throw 'Different ONS edition'}
    $rows=(ReadXmlPart worksheets/sheet5).worksheet.sheetData.row
    $rows | Select-Object -Skip 6 -First 101 | ForEach-Object {($_.c.v | Select-Object -First 6) -join ' '} | Set-Content docs/research/benchmarks/phase_h/ons-males.txt -Encoding ASCII
}finally{$z.Dispose()}

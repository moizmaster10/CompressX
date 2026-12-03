param(
    [string]$OutDir = "bench_data"
)

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

# 1. 20 MB text-like dataset
$textPath = Join-Path $OutDir "text_20mb.txt"
$phrase = [System.Text.Encoding]::ASCII.GetBytes("CompressX benchmark line: adaptive compression with Huffman, RLE, and LZ77.`r`n")
$target20 = 20 * 1024 * 1024
$fs = [System.IO.File]::Create($textPath)
try {
    $written = 0
    while ($written -lt $target20) {
        $toWrite = [Math]::Min($phrase.Length, $target20 - $written)
        $fs.Write($phrase, 0, $toWrite)
        $written += $toWrite
    }
} finally {
    $fs.Dispose()
}

# 2. 50 MB repetitive dataset
$repPath = Join-Path $OutDir "repetitive_50mb.bin"
$chunk = New-Object byte[] (1024 * 1024)
for ($i = 0; $i -lt $chunk.Length; $i++) { $chunk[$i] = [byte](65 + ($i % 4)) }
$fs = [System.IO.File]::Create($repPath)
try {
    for ($m = 0; $m -lt 50; $m++) { $fs.Write($chunk, 0, $chunk.Length) }
} finally {
    $fs.Dispose()
}

# 3. 100 MB random dataset
$rndPath = Join-Path $OutDir "random_100mb.bin"
$rng = [System.Security.Cryptography.RandomNumberGenerator]::Create()
$fs = [System.IO.File]::Create($rndPath)
try {
    for ($m = 0; $m -lt 100; $m++) {
        $rng.GetBytes($chunk)
        $fs.Write($chunk, 0, $chunk.Length)
    }
} finally {
    $fs.Dispose()
    $rng.Dispose()
}

Write-Output "Generated datasets in $OutDir"

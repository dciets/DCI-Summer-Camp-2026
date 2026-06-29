<?php
function recv_file(): string|false {
    $hdr = fread(STDIN, 4);
    if ($hdr === false || strlen($hdr) < 4)
        return false;
    $size = unpack('V', $hdr)[1];
    if ($size === 0 || $size > 10 * 1024 * 1024)
        return false;
    $data = '';
    while (strlen($data) < $size) {
        $chunk = fread(STDIN, $size - strlen($data));
        if ($chunk === false || $chunk === '')
            return false;
        $data .= $chunk;
    }
    return $data;
}

$base = get_leak();
fwrite(STDOUT, "leak: " . pack('Q', $base) . "\n");
fwrite(STDOUT, "Send picture\n");

while (true) {
    $data = recv_file();
    if ($data === false)
        break;

    $magic4 = substr($data, 0, 4);
    $magic6 = substr($data, 0, 6);

    if ($magic6 === 'GIF87a' || $magic6 === 'GIF89a') {
        $result = read_gif_metadata($data);
    } elseif ($magic4 === "\x89PNG") {
        $result = read_png_metadata($data);
    } else {
        fwrite(STDOUT, "Unknown file format\n");
        continue;
    }

    if ($result === false) {
        fwrite(STDOUT, "Failed to parse metadata\n");
    } else {
        foreach ($result as $key => $val) {
            fwrite(STDOUT, strtolower($key) . ": " . $val . "\n");
        }
        fwrite(STDOUT, "\n");
    }
}

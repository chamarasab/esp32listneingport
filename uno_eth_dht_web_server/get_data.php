<?php
header('Content-Type: application/json; charset=utf-8');
header('Cache-Control: no-store, no-cache, must-revalidate, max-age=0');

$cacheFile = __DIR__ . '/latest_uno.json';
$cacheMaxAgeSec = 8;

$cached = null;
$cacheAge = null;
if (is_file($cacheFile)) {
    $rawCache = file_get_contents($cacheFile);
    $decoded = json_decode($rawCache, true);
    if (is_array($decoded)) {
        $cached = $decoded;
        $cacheAge = max(0, time() - filemtime($cacheFile));
    }
}

if (is_array($cached) && is_int($cacheAge) && $cacheAge <= $cacheMaxAgeSec) {
    $cached['ok'] = true;
    $cached['source'] = 'push-cache';
    $cached['cache_age_sec'] = $cacheAge;
    $cached['time'] = date('c');
    $cached['uno_url'] = 'http://192.168.8.134:8090/push_data.php';
    echo json_encode($cached);
    exit;
}

http_response_code(502);
echo json_encode([
    'ok' => false,
    'error' => 'No fresh push data',
    'detail' => 'Run PHP server and keep UNO online: php -S 192.168.8.134:8090',
    'cache_age_sec' => $cacheAge,
    'uno_url' => 'http://192.168.8.134:8090/push_data.php',
    'time' => date('c'),
]);

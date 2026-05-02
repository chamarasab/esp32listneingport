<?php
header('Content-Type: application/json; charset=utf-8');
header('Cache-Control: no-store, no-cache, must-revalidate, max-age=0');

$expectedKey = 'uno_dht_push_v1';
$key = isset($_GET['key']) ? (string)$_GET['key'] : '';
if ($key !== $expectedKey) {
    http_response_code(403);
    echo json_encode([
        'ok' => false,
        'error' => 'Forbidden',
    ]);
    exit;
}

$tempRaw = isset($_GET['temperature_c']) ? $_GET['temperature_c'] : null;
$humRaw = isset($_GET['humidity']) ? $_GET['humidity'] : null;
$linkRaw = isset($_GET['link']) ? $_GET['link'] : 'UNKNOWN';

$temp = filter_var($tempRaw, FILTER_VALIDATE_FLOAT);
$humidity = filter_var($humRaw, FILTER_VALIDATE_FLOAT);
$link = strtoupper(substr(preg_replace('/[^A-Z]/', '', (string)$linkRaw), 0, 8));
if ($link === '') {
    $link = 'UNKNOWN';
}

if ($temp === false || $humidity === false) {
    http_response_code(400);
    echo json_encode([
        'ok' => false,
        'error' => 'Invalid payload',
    ]);
    exit;
}

$payload = [
    'temperature_c' => round((float)$temp, 1),
    'humidity' => round((float)$humidity, 1),
    'link' => $link,
    'received_at' => date('c'),
    'source_ip' => isset($_SERVER['REMOTE_ADDR']) ? $_SERVER['REMOTE_ADDR'] : null,
];

$cacheFile = __DIR__ . '/latest_uno.json';
$ok = file_put_contents($cacheFile, json_encode($payload, JSON_UNESCAPED_SLASHES), LOCK_EX);
if ($ok === false) {
    http_response_code(500);
    echo json_encode([
        'ok' => false,
        'error' => 'Cache write failed',
    ]);
    exit;
}

echo json_encode([
    'ok' => true,
    'stored' => true,
]);

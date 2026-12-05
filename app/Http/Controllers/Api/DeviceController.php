<?php

namespace App\Http\Controllers\Api;

use App\Http\Controllers\Controller;
use App\Models\RfidModel;
use Illuminate\Http\Request;
use Illuminate\Support\Facades\Validator;
use Illuminate\Support\Str;

class DeviceController extends Controller
{
    /**
     * Auto-provisioning endpoint untuk device RFID baru/restart.
     * Device mengirim MAC address dan menerima status pairing atau API Key jika sudah aktif.
     */
    public function provision(Request $request)
    {
        $validator = Validator::make($request->all(), [
            'mac_address' => 'required|string|max:17',
            'fw_version' => 'nullable|string|max:32',
        ]);

        if ($validator->fails()) {
            return response()->json([
                'status' => 'error',
                'message' => 'Validasi gagal',
                'errors' => $validator->errors(),
            ], 422);
        }

        $mac = strtoupper(trim($request->input('mac_address')));
        $fwVersion = $request->input('fw_version');

        $device = RfidModel::where('mac_address', $mac)->first();

        if (!$device) {
            $suffix = substr(str_replace(':', '', $mac), -6);
            $pairingCode = str_pad((string) random_int(0, 999999), 6, '0', STR_PAD_LEFT);

            $device = RfidModel::create([
                'rfid_name' => 'Device-' . $suffix,
                'api_key' => Str::random(32),
                'mac_address' => $mac,
                'pairing_code' => $pairingCode,
                'status' => 'pending',
                'firmware_version' => $fwVersion,
                'ip_address' => $request->ip(),
                'health_status' => 'offline',
                'last_heartbeat' => now(),
            ]);

            return response()->json([
                'status' => 'pending',
                'pairing_code' => $device->pairing_code,
                'device_name' => $device->rfid_name,
                'message' => 'Menunggu persetujuan admin',
            ], 200);
        }

        $device->update([
            'firmware_version' => $fwVersion ?? $device->firmware_version,
            'ip_address' => $request->ip(),
            'last_heartbeat' => now(),
        ]);

        if ($device->status === 'disabled') {
            return response()->json([
                'status' => 'disabled',
                'message' => 'Device dinonaktifkan oleh admin',
            ], 403);
        }

        if ($device->status === 'pending') {
            return response()->json([
                'status' => 'pending',
                'pairing_code' => $device->pairing_code,
                'device_name' => $device->rfid_name,
                'message' => 'Menunggu persetujuan admin',
            ], 200);
        }

        return response()->json([
            'status' => 'active',
            'api_key' => $device->api_key,
            'device_name' => $device->rfid_name,
            'device_id' => $device->id,
        ], 200);
    }

    /**
     * Endpoint heartbeat berkala dari device untuk monitoring kesehatan,
     * sinkronisasi waktu, remote command, dan pengecekan update OTA.
     */
    public function heartbeat(Request $request)
    {
        $apiKey = $request->header('X-API-Key') ?? $request->input('api_key');

        if (!$apiKey) {
            return response()->json([
                'status' => 'error',
                'message' => 'API Key wajib disertakan',
            ], 401);
        }

        $device = RfidModel::where('api_key', $apiKey)->first();

        if (!$device) {
            return response()->json([
                'status' => 'invalid',
                'message' => 'API Key tidak valid',
            ], 401);
        }

        if ($device->status !== 'active') {
            return response()->json([
                'status' => $device->status,
                'message' => 'Device belum aktif atau dinonaktifkan',
            ], 403);
        }

        $rfidOk = $request->has('rfid_ok') ? filter_var($request->input('rfid_ok'), FILTER_VALIDATE_BOOLEAN) : true;
        $rtcOk = $request->has('rtc_ok') ? filter_var($request->input('rtc_ok'), FILTER_VALIDATE_BOOLEAN) : true;
        $offlineCount = (int) $request->input('offline_pending_count', 0);
        $rssi = $request->has('rssi') ? (int) $request->input('rssi') : null;
        $fwVersion = $request->input('fw_version', $device->firmware_version);

        if (!$rfidOk) {
            $healthStatus = 'error';
        } elseif (!$rtcOk || $offlineCount > 50 || ($rssi !== null && $rssi < -85)) {
            $healthStatus = 'warning';
        } else {
            $healthStatus = 'online';
        }

        $pendingCommand = $device->pending_command;

        $device->update([
            'last_seen' => now(),
            'last_heartbeat' => now(),
            'wifi_rssi' => $rssi,
            'free_heap' => $request->has('free_heap') ? (int) $request->input('free_heap') : $device->free_heap,
            'uptime_seconds' => $request->has('uptime') ? (int) $request->input('uptime') : $device->uptime_seconds,
            'rfid_ok' => $rfidOk,
            'rtc_ok' => $rtcOk,
            'offline_pending_count' => $offlineCount,
            'firmware_version' => $fwVersion,
            'ip_address' => $request->ip(),
            'health_status' => $healthStatus,
            'pending_command' => null,
        ]);

        $otaAvailable = !empty($device->ota_target_version)
            && !empty($device->ota_url)
            && $device->ota_target_version !== $fwVersion;

        return response()->json([
            'status' => 'ok',
            'server_time' => now('Asia/Jakarta')->toIso8601String(),
            'unix_time' => now()->timestamp,
            'command' => $pendingCommand,
            'ota' => [
                'available' => $otaAvailable,
                'version' => $otaAvailable ? $device->ota_target_version : null,
                'url' => $otaAvailable ? $device->ota_url : null,
            ],
        ], 200);
    }
    public function index(Request $request)
    {
        $devices = RfidModel::orderBy('rfid_name', 'asc')
        ->select([
            'id',
            'rfid_name as nama_device',
        ])
        ->get();
        
        return response()->json([
            'success' => true,
            'data' => $devices
        ]);
    }

    public function store(Request $request)
    {
        $validator = Validator::make($request->all(), [
            'rfid_name' => 'required|string|max:100',
        ]);

        if ($validator->fails()) {
            return response()->json([
                'success' => false,
                'message' => 'Validasi gagal',
                'errors' => $validator->errors()
            ], 422);
        }

        $device = RfidModel::create($request->all());

        return response()->json([
            'success' => true,
            'message' => 'Device berhasil ditambahkan',
            'data' => $device
        ], 201);
    }

    public function update(Request $request, $id)
    {
        $device = RfidModel::find($id);
        
        if (!$device) {
            return response()->json([
                'success' => false,
                'message' => 'Device tidak ditemukan'
            ], 404);
        }

        $validator = Validator::make($request->all(), [
            'rfid_name' => 'sometimes|required|string|max:100',
            
        ]);

        if ($validator->fails()) {
            return response()->json([
                'success' => false,
                'message' => 'Validasi gagal',
                'errors' => $validator->errors()
            ], 422);
        }

        $device->update($request->all());

        return response()->json([
            'success' => true,
            'message' => 'Device berhasil diperbarui',
            'data' => $device
        ]);
    }

    public function destroy($id)
    {
        $device = RfidModel::find($id);
        
        if (!$device) {
            return response()->json([
                'success' => false,
                'message' => 'Device tidak ditemukan'
            ], 404);
        }

        // Cek apakah device memiliki kartu RFID
        if ($device->kartuRfid()->count() > 0) {
            return response()->json([
                'success' => false,
                'message' => 'Tidak dapat menghapus device yang masih memiliki kartu RFID terdaftar'
            ], 400);
        }

        $device->delete();

        return response()->json([
            'success' => true,
            'message' => 'Device berhasil dihapus'
        ]);
    }
}
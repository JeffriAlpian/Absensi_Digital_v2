<?php

namespace Tests\Feature;

use App\Models\Absensi;
use App\Models\Guru;
use App\Models\KartuRfid;
use App\Models\ProfilSekolah;
use App\Models\RfidModel;
use Carbon\Carbon;
use Illuminate\Foundation\Testing\RefreshDatabase;
use Tests\TestCase;

class DeviceProvisioningAndHeartbeatTest extends TestCase
{
    use RefreshDatabase;

    public function test_auto_provisioning_creates_pending_device_then_returns_api_key_after_active(): void
    {
        $response = $this->postJson('/api/device/provision', [
            'mac_address' => 'aa:bb:cc:dd:ee:01',
            'fw_version' => '2.1.0',
        ]);

        $response->assertStatus(200)
            ->assertJson([
                'status' => 'pending',
                'device_name' => 'Device-DDEE01',
            ])
            ->assertJsonStructure(['pairing_code']);

        $device = RfidModel::where('mac_address', 'AA:BB:CC:DD:EE:01')->firstOrFail();
        $this->assertEquals('pending', $device->status);
        $this->assertNotEmpty($device->pairing_code);

        // Pending device cannot record attendance
        $absenPending = $this->postJson('/api/rfid/catat', [
            'api_key' => $device->api_key,
            'uid' => '12345678',
        ]);
        $absenPending->assertStatus(403);

        // Simulate admin approval
        $device->update([
            'rfid_name' => 'Gerbang Utama',
            'status' => 'active',
            'pairing_code' => null,
        ]);

        $activeResponse = $this->postJson('/api/device/provision', [
            'mac_address' => 'AA:BB:CC:DD:EE:01',
            'fw_version' => '2.1.0',
        ]);

        $activeResponse->assertStatus(200)
            ->assertJson([
                'status' => 'active',
                'api_key' => $device->api_key,
                'device_name' => 'Gerbang Utama',
                'device_id' => $device->id,
            ]);
    }

    public function test_heartbeat_updates_telemetry_and_delivers_command_and_ota(): void
    {
        $device = RfidModel::create([
            'rfid_name' => 'Gerbang Barat',
            'api_key' => 'test-secret-key-1234567890123456',
            'mac_address' => 'AA:BB:CC:DD:EE:02',
            'status' => 'active',
            'pending_command' => 'reboot',
            'ota_target_version' => '2.2.0',
            'ota_url' => 'https://example.com/firmware/v2.2.0.bin',
        ]);

        $response = $this->withHeaders([
            'X-API-Key' => $device->api_key,
        ])->postJson('/api/device/heartbeat', [
            'rssi' => -62,
            'free_heap' => 32000,
            'uptime' => 3600,
            'rfid_ok' => true,
            'rtc_ok' => true,
            'offline_pending_count' => 3,
            'fw_version' => '2.1.0',
        ]);

        $response->assertStatus(200)
            ->assertJson([
                'status' => 'ok',
                'command' => 'reboot',
                'ota' => [
                    'available' => true,
                    'version' => '2.2.0',
                    'url' => 'https://example.com/firmware/v2.2.0.bin',
                ],
            ]);

        $device->refresh();
        $this->assertEquals('online', $device->health_status);
        $this->assertEquals(-62, $device->wifi_rssi);
        $this->assertEquals(3, $device->offline_pending_count);
        $this->assertNull($device->pending_command);
    }

    public function test_heartbeat_marks_error_when_rfid_fails(): void
    {
        $device = RfidModel::create([
            'rfid_name' => 'Gerbang Timur',
            'api_key' => 'test-secret-key-6543210987654321',
            'status' => 'active',
        ]);

        $response = $this->postJson('/api/device/heartbeat', [
            'api_key' => $device->api_key,
            'rssi' => -70,
            'rfid_ok' => false,
            'rtc_ok' => true,
            'fw_version' => '2.1.0',
        ]);

        $response->assertStatus(200);
        $this->assertEquals('error', $device->fresh()->health_status);
    }

    public function test_offline_sync_uses_device_timestamp_for_lateness_check(): void
    {
        Carbon::setTestNow(Carbon::parse('2026-12-05 11:00:00', 'Asia/Jakarta'));

        ProfilSekolah::create([
            'nama_sekolah' => 'SMK Test',
            'jam_masuk_guru' => '07:00:00',
            'jam_pulang_guru' => '14:00:00',
        ]);

        $device = RfidModel::create([
            'rfid_name' => 'Gerbang Utama',
            'api_key' => 'offline-sync-key-123456789012345',
            'status' => 'active',
        ]);

        $guru = Guru::create([
            'nama' => 'Budi Santoso',
            'status' => 'aktif',
        ]);

        KartuRfid::create([
            'uid' => 'AABBCCDD',
            'guru_id' => $guru->id,
            'device_id' => $device->id,
        ]);

        $response = $this->withHeaders([
            'X-API-Key' => $device->api_key,
        ])->postJson('/api/rfid/catat', [
            'api_key' => $device->api_key,
            'uid' => 'AABBCCDD',
            'tanggal' => '2026-12-05',
            'jam' => '06:45:00',
        ]);

        $response->assertStatus(200)
            ->assertJson([
                'status' => 'masuk',
                'tanggal' => '2026-12-05',
                'jam' => '06:45:00',
            ]);

        $absensi = Absensi::where('guru_id', $guru->id)->firstOrFail();
        $this->assertEquals('', $absensi->keterangan);

        Carbon::setTestNow();
    }
}

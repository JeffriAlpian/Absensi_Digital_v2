<?php

use Illuminate\Database\Migrations\Migration;
use Illuminate\Database\Schema\Blueprint;
use Illuminate\Support\Facades\Schema;

return new class extends Migration
{
    /**
     * Run the migrations.
     */
    public function up(): void
    {
        Schema::table('rfid_model', function (Blueprint $table) {
            $table->string('mac_address', 17)->nullable()->unique()->after('api_key');
            $table->string('pairing_code', 10)->nullable()->after('mac_address');
            $table->enum('status', ['pending', 'active', 'disabled'])->default('active')->after('pairing_code');

            // Telemetry & Health Monitoring
            $table->string('firmware_version', 32)->nullable()->after('status');
            $table->string('ip_address', 45)->nullable()->after('firmware_version');
            $table->integer('wifi_rssi')->nullable()->after('ip_address');
            $table->integer('free_heap')->nullable()->after('wifi_rssi');
            $table->unsignedBigInteger('uptime_seconds')->nullable()->after('free_heap');
            $table->boolean('rfid_ok')->default(true)->after('uptime_seconds');
            $table->boolean('rtc_ok')->default(true)->after('rfid_ok');
            $table->integer('offline_pending_count')->default(0)->after('rtc_ok');
            $table->enum('health_status', ['online', 'warning', 'offline', 'error'])->default('offline')->after('offline_pending_count');
            $table->timestamp('last_heartbeat')->nullable()->after('last_seen');

            // Remote Command & OTA Update
            $table->string('pending_command', 50)->nullable()->after('last_heartbeat');
            $table->string('ota_target_version', 32)->nullable()->after('pending_command');
            $table->string('ota_url', 500)->nullable()->after('ota_target_version');
        });
    }

    /**
     * Reverse the migrations.
     */
    public function down(): void
    {
        Schema::table('rfid_model', function (Blueprint $table) {
            $table->dropUnique(['mac_address']);
            $table->dropColumn([
                'mac_address',
                'pairing_code',
                'status',
                'firmware_version',
                'ip_address',
                'wifi_rssi',
                'free_heap',
                'uptime_seconds',
                'rfid_ok',
                'rtc_ok',
                'offline_pending_count',
                'health_status',
                'last_heartbeat',
                'pending_command',
                'ota_target_version',
                'ota_url',
            ]);
        });
    }
};

<?php

namespace App\Console\Commands;

use App\Models\RfidModel;
use Illuminate\Console\Command;
use Illuminate\Support\Facades\Http;
use Illuminate\Support\Facades\Log;

class CheckDeviceHealth extends Command
{
    /**
     * The name and signature of the console command.
     *
     * @var string
     */
    protected $signature = 'device:check-health {--minutes=15 : Batas menit tanpa heartbeat sebelum dianggap offline}';

    /**
     * The console command description.
     *
     * @var string
     */
    protected $description = 'Mengecek kesehatan device RFID dan mengirim notifikasi Telegram jika ada device offline atau error';

    /**
     * Execute the console command.
     */
    public function handle(): int
    {
        $minutes = (int) $this->option('minutes');
        $threshold = now()->subMinutes($minutes);

        $devices = RfidModel::where('status', 'active')->get();
        $alerts = [];

        foreach ($devices as $device) {
            $lastPing = $device->last_heartbeat ?? $device->last_seen;
            $isTimedOut = !$lastPing || $lastPing->lt($threshold);

            if ($isTimedOut && $device->health_status !== 'offline') {
                $device->update(['health_status' => 'offline']);
                $lastPingText = $lastPing ? $lastPing->format('d-m-Y H:i') : 'Belum pernah';
                $alerts[] = "🔴 <b>{$device->rfid_name}</b> OFFLINE (terakhir aktif: {$lastPingText})";
            } elseif (!$isTimedOut && !$device->rfid_ok) {
                $alerts[] = "🚨 <b>{$device->rfid_name}</b> ERROR HARDWARE: Modul RFID tidak merespons!";
            }
        }

        if (!empty($alerts)) {
            $this->sendTelegramAlert($alerts);
        }

        $this->info('Pengecekan kesehatan device selesai. Total alert: ' . count($alerts));

        return self::SUCCESS;
    }

    private function sendTelegramAlert(array $alerts): void
    {
        $botToken = config('services.telegram.bot_token');
        $chatId = config('services.telegram.chat_id');

        if (empty($botToken) || empty($chatId)) {
            Log::warning('CheckDeviceHealth: TELEGRAM_BOT_TOKEN atau TELEGRAM_CHAT_ID belum diset di .env.');
            return;
        }

        $message = "⚠️ <b>PERINGATAN KESEHATAN DEVICE RFID</b>\n\n"
            . implode("\n", $alerts)
            . "\n\nWaktu cek: " . now('Asia/Jakarta')->format('d-m-Y H:i:s');

        try {
            Http::timeout(10)->post("https://api.telegram.org/bot{$botToken}/sendMessage", [
                'chat_id' => $chatId,
                'text' => $message,
                'parse_mode' => 'HTML',
            ]);
        } catch (\Exception $e) {
            Log::error('Gagal mengirim alert Telegram device health: ' . $e->getMessage());
        }
    }
}

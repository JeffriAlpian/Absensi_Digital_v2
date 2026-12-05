<?php

namespace App\Models;

use Illuminate\Database\Eloquent\Model;

class RfidModel extends Model
{
    protected $table = 'rfid_model';

    protected $guarded = ['id'];

    protected $casts = [
        'rfid_ok' => 'boolean',
        'rtc_ok' => 'boolean',
        'last_seen' => 'datetime',
        'last_heartbeat' => 'datetime',
    ];

    public function kartuRfid()
    {
        return $this->hasMany(KartuRfid::class, 'device_id');
    }

    /**
     * Status kesehatan efektif (otomatis dianggap offline jika tidak ada heartbeat > 15 menit).
     */
    public function getEffectiveHealthStatusAttribute(): string
    {
        if ($this->status !== 'active') {
            return 'offline';
        }

        $lastPing = $this->last_heartbeat ?? $this->last_seen;
        if (!$lastPing || $lastPing->lt(now()->subMinutes(15))) {
            return 'offline';
        }

        return $this->health_status ?? 'online';
    }
}

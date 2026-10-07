<?php

namespace App\Models;

use Illuminate\Database\Eloquent\Factories\HasFactory;
use Illuminate\Database\Eloquent\Model;

class KartuUjian extends Model
{
    use HasFactory;

    protected $table = 'kartu_ujians';

    protected $fillable = [
        'id_siswa',
        'nomor_ujian',
        'ruang',
        'sesi',
    ];

    public function siswa()
    {
        return $this->belongsTo(Siswa::class, 'id_siswa');
    }
}

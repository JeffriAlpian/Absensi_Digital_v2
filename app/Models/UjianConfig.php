<?php

namespace App\Models;

use Illuminate\Database\Eloquent\Factories\HasFactory;
use Illuminate\Database\Eloquent\Model;

class UjianConfig extends Model
{
    use HasFactory;

    protected $table = 'ujian_configs';

    protected $fillable = [
        'nama_ujian',
        'tahun_pelajaran',
        'semester',
        'tanggal_mulai',
        'tanggal_selesai',
        'kepala_sekolah',
        'nip_kepala_sekolah',
        'tanda_tangan', 
        'desain_kartu_ujian', 
    ];
}

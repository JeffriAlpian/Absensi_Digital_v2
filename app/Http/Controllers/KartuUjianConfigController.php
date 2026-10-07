<?php

namespace App\Http\Controllers;

use App\Models\UjianConfig;
use App\Models\KartuUjian;
use App\Models\Siswa;
use App\Models\Kelas;
use Illuminate\Http\Request;
use Illuminate\Support\Facades\Storage;

class KartuUjianConfigController extends Controller
{
    public function index()
    {
        $config = UjianConfig::first();
        $kelas = Kelas::orderBy('nama_kelas', 'ASC')->get();
        return view('kartu_ujian.config', compact('config', 'kelas'));
    }

    public function updateConfig(Request $request)
    {
        $request->validate([
            'nama_ujian' => 'required|string',
            'tahun_pelajaran' => 'required|string',
            'tanggal_mulai' => 'nullable|date',
            'tanggal_selesai' => 'nullable|date',
            'desain_kartu_ujian' => 'nullable|image|mimes:jpeg,png,jpg|max:2048',
        ]);

        $config = UjianConfig::first();
        if (!$config) {
            $config = new UjianConfig();
        }

        $config->nama_ujian = $request->nama_ujian;
        $config->tahun_pelajaran = $request->tahun_pelajaran;
        $config->semester = $request->semester;
        $config->tanggal_mulai = $request->tanggal_mulai;
        $config->tanggal_selesai = $request->tanggal_selesai;
        $config->kepala_sekolah = $request->kepala_sekolah;
        $config->nip_kepala_sekolah = $request->nip_kepala_sekolah;

        if ($request->hasFile('desain_kartu_ujian')) {
            $file = $request->file('desain_kartu_ujian');
            $filename = time() . '_bg_ujian.' . $file->getClientOriginalExtension();
            $file->storeAs('public/desain_kartu', $filename);
            $config->desain_kartu_ujian = 'desain_kartu/' . $filename;
        }

        if ($request->hasFile('tanda_tangan')) {
            $file = $request->file('tanda_tangan');
            $filename = time() . '_ttd.' . $file->getClientOriginalExtension();
            $file->storeAs('public/ttd', $filename);
            $config->tanda_tangan = 'ttd/' . $filename;
        }

        $config->save();

        return redirect()->back()->with('success', 'Konfigurasi Kartu Ujian berhasil disimpan.');
    }

    public function generateNomor()
    {
        $siswas = Siswa::where('status', 'aktif')->orderBy('id_kelas')->orderBy('nama')->get();
        
        $counter = 1;
        foreach ($siswas as $siswa) {
            $nomor_urut = str_pad($counter, 3, '0', STR_PAD_LEFT);
            // Format 08-338-001(id)-8
            $nomor_ujian = "08-338-{$siswa->id}-8";

            KartuUjian::updateOrCreate(
                ['id_siswa' => $siswa->id],
                ['nomor_ujian' => $nomor_ujian]
            );
            $counter++;
        }

        return redirect()->back()->with('success', 'Nomor Ujian berhasil di-generate untuk semua siswa aktif.');
    }
}

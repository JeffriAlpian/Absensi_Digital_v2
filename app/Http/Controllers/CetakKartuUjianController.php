<?php

namespace App\Http\Controllers;

use App\Models\Siswa;
use App\Models\UjianConfig;
use App\Models\KartuUjian;
use FPDF;
use Illuminate\Http\Request;

class CetakKartuUjianController extends Controller
{
    public function cetakSemua()
    {
        $dataSiswa = Siswa::with(['kelas', 'kartuUjian'])
            ->where('status', 'aktif')
            ->orderBy('nama', 'ASC')
            ->get();

        return $this->prosesCetakPDF($dataSiswa, 'Kartu_Ujian_Semua');
    }

    public function cetakPerKelas($kelas_id)
    {
        $dataSiswa = Siswa::with(['kelas', 'kartuUjian'])
            ->where('status', 'aktif')
            ->where('id_kelas', $kelas_id)
            ->orderBy('nama', 'ASC')
            ->get();

        if ($dataSiswa->isEmpty()) {
            return "<script>alert('Tidak ada data siswa di kelas ini!'); window.close();</script>";
        }

        $namaKelas = $dataSiswa->first()->kelas->nama_kelas ?? 'Kelas';
        $judulFile = 'Kartu_Ujian_' . str_replace(' ', '_', $namaKelas);

        return $this->prosesCetakPDF($dataSiswa, $judulFile);
    }

    public function cetakBanyak(Request $request)
    {
        $ids = $request->input('ids');

        if (empty($ids)) {
            return "<script>alert('Pilih minimal satu siswa!'); window.close();</script>";
        }

        $dataSiswa = Siswa::with(['kelas', 'kartuUjian'])
            ->whereIn('id', $ids)
            ->where('status', 'aktif')
            ->orderBy('nama', 'ASC')
            ->get();

        return $this->prosesCetakPDF($dataSiswa, 'Kartu_Ujian_Terpilih');
    }

    private function prosesCetakPDF($dataSiswa, $judulFile)
    {
        $config = UjianConfig::first();
        $background_path = $config && $config->desain_kartu_ujian ? public_path('storage/' . $config->desain_kartu_ujian) : '';

        // Setup Ukuran Kertas A4 (210 x 297 mm)
        $pdf = new Fpdf('P', 'mm', 'A4');
        $pdf->SetAutoPageBreak(false);
        $pdf->SetMargins(0, 0, 0);

        if ($dataSiswa->isEmpty()) {
            $pdf->AddPage();
            $pdf->SetFont('Arial', 'B', 12);
            $pdf->Cell(0, 10, 'Tidak ada data.', 0, 1, 'C');
            return response($pdf->Output('S'), 200)->header('Content-Type', 'application/pdf');
        }

        // Ukuran Kartu
        $card_width = 90; // mm
        $card_height = 55; // mm
        $margin_x = 10;
        $margin_y = 10;
        $gap_x = 10;
        $gap_y = 5;
        
        $cards_per_row = 2;
        $cards_per_col = 5;
        $cards_per_page = $cards_per_row * $cards_per_col;

        $count = 0;

        foreach ($dataSiswa as $siswa) {
            if ($count % $cards_per_page == 0) {
                $pdf->AddPage();
            }

            $col = $count % $cards_per_row;
            $row = floor(($count % $cards_per_page) / $cards_per_row);

            $x = $margin_x + ($col * ($card_width + $gap_x));
            $y = $margin_y + ($row * ($card_height + $gap_y));

            // 1. Gambar Background
            if (file_exists($background_path)) {
                $pdf->Image($background_path, $x, $y, $card_width, $card_height);
            } else {
                $pdf->SetFillColor(255, 255, 255);
                $pdf->SetDrawColor(0, 0, 0);
                $pdf->Rect($x, $y, $card_width, $card_height, 'DF');
            }

            // Data yang ditampilkan di kartu: judul, nomor, nama, ttl, kelas
            $nama_ujian = $config ? $config->nama_ujian : 'UJIAN SEKOLAH';
            $nomor_ujian = $siswa->kartuUjian ? $siswa->kartuUjian->nomor_ujian : '-';
            $nama = $this->shortenName($siswa->nama);
            $ttl = $siswa->tempat_lahir . ', ' . date('d/m/Y', strtotime($siswa->tanggal_lahir));
            $kelas = $siswa->kelas ? $siswa->kelas->nama_kelas : '-';

            // Title
            $pdf->SetXY($x, $y + 5);
            $pdf->SetFont('Arial', 'B', 10);
            $pdf->Cell($card_width, 5, strtoupper($nama_ujian), 0, 1, 'C');

            // Render Biodata
            $labelW = 20;
            $gap = 2;
            $startX = $x + 5;
            $valW = $card_width - $labelW - $gap - 10;
            $lineH = 4.5;
            $curY = $y + 15;

            $pdf->SetFont('Arial', 'B', 8);

            // Nomor
            $pdf->SetXY($startX, $curY);
            $pdf->Cell($labelW, $lineH, 'Nomor Ujian', 0, 0, 'L');
            $pdf->Cell($gap, $lineH, ':', 0, 0, 'C');
            $pdf->Cell($valW, $lineH, $nomor_ujian, 0, 1, 'L');

            // Nama
            $curY += $lineH;
            $pdf->SetXY($startX, $curY);
            $pdf->Cell($labelW, $lineH, 'Nama Siswa', 0, 0, 'L');
            $pdf->Cell($gap, $lineH, ':', 0, 0, 'C');
            $pdf->Cell($valW, $lineH, $nama, 0, 1, 'L');

            // TTL
            $curY += $lineH;
            $pdf->SetXY($startX, $curY);
            $pdf->Cell($labelW, $lineH, 'TTL', 0, 0, 'L');
            $pdf->Cell($gap, $lineH, ':', 0, 0, 'C');
            $pdf->Cell($valW, $lineH, $ttl, 0, 1, 'L');

            // Kelas
            $curY += $lineH;
            $pdf->SetXY($startX, $curY);
            $pdf->Cell($labelW, $lineH, 'Kelas', 0, 0, 'L');
            $pdf->Cell($gap, $lineH, ':', 0, 0, 'C');
            $pdf->Cell($valW, $lineH, $kelas, 0, 1, 'L');

            // Foto placeholder or real foto
            $fotoW = 15;
            $fotoH = 20;
            $fotoX = $x + $card_width - $fotoW - 5;
            $fotoY = $curY - ($lineH * 2);

            $foto_path = $siswa->foto ? public_path('storage/foto_siswa/' . $siswa->foto) : null;
            if ($foto_path && file_exists($foto_path)) {
                $pdf->Image($foto_path, $fotoX, $fotoY, $fotoW, $fotoH);
            } else {
                $pdf->SetDrawColor(200, 200, 200);
                $pdf->Rect($fotoX, $fotoY, $fotoW, $fotoH);
                $pdf->SetDrawColor(0, 0, 0);
            }

            $count++;
        }

        return response($pdf->Output('I', $judulFile.'.pdf'), 200)
            ->header('Content-Type', 'application/pdf');
    }

    private function shortenName($name)
    {
        $name = trim($name);
        if ($name === '') return '-';
        
        $words = preg_split('/\s+/u', $name, -1, PREG_SPLIT_NO_EMPTY);
        if (count($words) > 2) {
            $first_two = array_slice($words, 0, 2);
            $rest = array_slice($words, 2);
            $abbreviated = array_map(fn ($w) => mb_substr($w, 0, 1).'.', $rest);
            return implode(' ', array_merge($first_two, $abbreviated));
        }
        return implode(' ', $words);
    }
}

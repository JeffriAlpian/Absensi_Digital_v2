@extends('layouts.app')

@section('title', 'Konfigurasi Kartu Ujian')

@section('content')
<div class="flex flex-col gap-4">
    @if (session('success'))
        <div class="bg-green-100 border border-green-400 text-green-700 px-4 py-3 rounded relative">
            {{ session('success') }}
        </div>
    @endif

    <div class="bg-white dark:bg-[#181818] p-6 rounded-lg shadow-md">
        <h2 class="text-xl font-bold mb-4 dark:text-white">Pengaturan Kartu Ujian</h2>
        
        <form action="{{ route('kartu.ujian.config.update') }}" method="POST" enctype="multipart/form-data">
            @csrf
            
            <div class="grid grid-cols-1 md:grid-cols-2 gap-4">
                <div class="mb-4">
                    <label class="block text-gray-700 dark:text-gray-300 text-sm font-bold mb-2">Judul Ujian</label>
                    <input type="text" name="nama_ujian" value="{{ $config->nama_ujian ?? 'UJIAN SEKOLAH' }}" class="w-full border rounded-md px-3 py-2 bg-white dark:bg-[#282828] dark:text-white dark:border-[#333333]" required>
                </div>
                
                <div class="mb-4">
                    <label class="block text-gray-700 dark:text-gray-300 text-sm font-bold mb-2">Tahun Pelajaran</label>
                    <input type="text" name="tahun_pelajaran" value="{{ $config->tahun_pelajaran ?? '2023/2024' }}" class="w-full border rounded-md px-3 py-2 bg-white dark:bg-[#282828] dark:text-white dark:border-[#333333]" required>
                </div>

                <div class="mb-4">
                    <label class="block text-gray-700 dark:text-gray-300 text-sm font-bold mb-2">Tanggal Mulai Ujian</label>
                    <input type="date" name="tanggal_mulai" value="{{ $config->tanggal_mulai ?? '' }}" class="w-full border rounded-md px-3 py-2 bg-white dark:bg-[#282828] dark:text-white dark:border-[#333333]">
                </div>

                <div class="mb-4">
                    <label class="block text-gray-700 dark:text-gray-300 text-sm font-bold mb-2">Tanggal Selesai Ujian</label>
                    <input type="date" name="tanggal_selesai" value="{{ $config->tanggal_selesai ?? '' }}" class="w-full border rounded-md px-3 py-2 bg-white dark:bg-[#282828] dark:text-white dark:border-[#333333]">
                </div>

                <div class="mb-4">
                    <label class="block text-gray-700 dark:text-gray-300 text-sm font-bold mb-2">Background Kartu Ujian (Kosongkan jika tidak ingin mengubah)</label>
                    <input type="file" name="desain_kartu_ujian" accept="image/*" class="w-full border rounded-md px-3 py-2 bg-white dark:bg-[#282828] dark:text-white dark:border-[#333333]">
                    @if(isset($config) && $config->desain_kartu_ujian)
                        <div class="mt-2">
                            <img src="{{ asset('storage/' . $config->desain_kartu_ujian) }}" class="w-32 h-auto border">
                        </div>
                    @endif
                </div>
            </div>

            <div class="mt-4">
                <button type="submit" class="bg-blue-600 hover:bg-blue-700 text-white px-4 py-2 rounded shadow">
                    <i class="fa-solid fa-save mr-2"></i>Simpan Pengaturan
                </button>
            </div>
        </form>
    </div>

    <div class="bg-white dark:bg-[#181818] p-6 rounded-lg shadow-md mt-4">
        <h2 class="text-xl font-bold mb-4 dark:text-white">Generate Nomor Ujian</h2>
        <p class="text-sm text-gray-600 dark:text-gray-400 mb-4">Fitur ini akan men-generate ulang nomor ujian untuk semua siswa yang aktif dengan format 08-338-001(id)-8. Lakukan ini jika ada siswa baru atau jika data nomor ujian masih kosong.</p>
        
        <form action="{{ route('kartu.ujian.generate') }}" method="POST" onsubmit="return confirm('Generate ulang nomor ujian untuk seluruh siswa aktif?');">
            @csrf
            <button type="submit" class="bg-green-600 hover:bg-green-700 text-white px-4 py-2 rounded shadow">
                <i class="fa-solid fa-sync mr-2"></i>Generate Nomor Ujian
            </button>
        </form>
    </div>
</div>
@endsection

@extends('layouts.app')

@section('title', 'Data Device RFID')

@section('content')
    <div class="flex-1 p-6">

        {{-- Menampilkan Pesan Sukses/Error --}}
        @if (session('success'))
            <div class="bg-green-100 border-l-4 border-green-500 text-green-700 p-4 mb-4 rounded shadow-sm relative"
                role="alert">
                <p class="font-bold">Berhasil!</p>
                <p>{{ session('success') }}</p>
                <span class="absolute top-0 bottom-0 right-0 px-4 py-3" onclick="this.parentElement.style.display='none';">
                    <i class="fa-solid fa-xmark text-green-500 cursor-pointer"></i>
                </span>
            </div>
        @endif

        @if ($errors->any())
            <div class="bg-red-50 border-l-4 border-red-500 text-red-700 p-4 mb-4 rounded shadow-sm">
                <p class="font-bold">Perhatian!</p>
                <ul class="list-disc list-inside text-sm">
                    @foreach ($errors->all() as $error)
                        <li>{{ $error }}</li>
                    @endforeach
                </ul>
            </div>
        @endif

        {{-- LOGIKA MODE EDIT/TAMBAH --}}
        @php
            $is_edit = isset($device_rfid_edit);
            $form_action = $is_edit ? route('device_rfid.update', $device_rfid_edit->id) : route('device_rfid.store');
            $card_title = $is_edit ? 'Edit Device RFID' : 'Tambah Device Baru';
            $btn_text = $is_edit ? 'Update' : 'Generate & Simpan';
            $btn_color = $is_edit ? 'bg-blue-600 hover:bg-blue-700' : 'bg-green-600 hover:bg-green-700';
            $btn_icon = $is_edit ? 'fa-save' : 'fa-microchip';
        @endphp

        {{-- FORM INPUT --}}
        <div class="bg-white dark:bg-[#181818] dark:text-white p-6 rounded-lg shadow-md mb-6 scroll-mt-20">
            <div class="flex justify-between items-center mb-4">
                <h2 class="text-xl font-bold text-gray-800 dark:text-white">
                    {{ $card_title }}
                    @if ($is_edit)
                        <span class="text-sm font-normal text-gray-500 dark:text-[#A7A7A7]">(Edit: {{ $device_rfid_edit->rfid_name }})</span>
                    @endif
                </h2>

                @if ($is_edit)
                    <a href="{{ route('device_rfid.index') }}" class="text-sm text-red-500 hover:underline">
                        <i class="fa-solid fa-times mr-1"></i> Batal Edit
                    </a>
                @endif
            </div>

            <form method="post" action="{{ $form_action }}" class="flex flex-wrap items-center gap-4">
                @csrf
                @if ($is_edit)
                    @method('PUT')
                @endif

                <div class="flex-grow">
                    <label for="rfid_name" class="block text-sm font-medium text-gray-700 dark:text-gray-200">Nama Device</label>
                    <input type="text" id="rfid_name" name="rfid_name"
                        class="mt-1 block w-full px-3 py-2 border border-gray-300 dark:border-[#333333] rounded-md shadow-sm focus:outline-none focus:ring-green-500 focus:border-green-500 sm:text-sm"
                        placeholder="Contoh: Gerbang Utama, Perpustakaan" required
                        value="{{ old('rfid_name', $is_edit ? $device_rfid_edit->rfid_name : '') }}">
                    @if (!$is_edit)
                        <p class="text-xs text-gray-500 dark:text-[#A7A7A7] mt-1">*API Key akan digenerate otomatis setelah disimpan.</p>
                    @endif
                </div>

                <button type="submit" name="simpan"
                    class="{{ $btn_color }} text-white font-bold py-2 px-4 rounded focus:ring-2 focus:ring-offset-2 h-[38px] mb-[1px] transition-colors">
                    <i class="fa-solid {{ $btn_icon }} mr-2"></i>{{ $btn_text }}
                </button>
            </form>
        </div>

        {{-- DEVICE MENUNGGU AKTIVASI (AUTO-PROVISIONING) --}}
        @if (isset($pending_devices) && $pending_devices->count() > 0)
            <div class="bg-amber-50 dark:bg-amber-950/30 border border-amber-300 dark:border-amber-700 rounded-lg shadow-md mb-6 overflow-hidden">
                <div class="px-6 py-4 bg-amber-100 dark:bg-amber-900/40 border-b border-amber-300 dark:border-amber-700 flex items-center justify-between">
                    <div class="flex items-center gap-2">
                        <i class="fa-solid fa-plug-circle-bolt text-amber-600 text-lg"></i>
                        <h3 class="text-lg font-bold text-amber-900 dark:text-amber-200">
                            Device Baru Menunggu Aktivasi ({{ $pending_devices->count() }})
                        </h3>
                    </div>
                    <span class="text-xs text-amber-700 dark:text-amber-300">Cocokkan Kode Pairing yang tampil di layar LCD alat</span>
                </div>
                <div class="overflow-x-auto">
                    <table class="min-w-full divide-y divide-amber-200 dark:divide-amber-800">
                        <thead class="bg-amber-50 dark:bg-amber-900/20">
                            <tr>
                                <th class="px-4 py-2 text-left text-xs font-bold text-amber-800 dark:text-amber-200 uppercase">Kode Pairing</th>
                                <th class="px-4 py-2 text-left text-xs font-bold text-amber-800 dark:text-amber-200 uppercase">MAC Address & Info</th>
                                <th class="px-4 py-2 text-left text-xs font-bold text-amber-800 dark:text-amber-200 uppercase">Nama Device & Aktivasi</th>
                            </tr>
                        </thead>
                        <tbody class="divide-y divide-amber-200 dark:divide-amber-800">
                            @foreach ($pending_devices as $pending)
                                <tr>
                                    <td class="px-4 py-3 whitespace-nowrap">
                                        <span class="inline-block bg-amber-600 text-white font-mono font-bold text-base px-3 py-1 rounded tracking-widest">
                                            {{ $pending->pairing_code }}
                                        </span>
                                    </td>
                                    <td class="px-4 py-3 text-xs text-gray-700 dark:text-gray-200">
                                        <div class="font-mono font-semibold">{{ $pending->mac_address }}</div>
                                        <div class="text-gray-500 dark:text-gray-400">
                                            IP: {{ $pending->ip_address ?? '-' }} | FW: {{ $pending->firmware_version ?? '-' }}
                                        </div>
                                    </td>
                                    <td class="px-4 py-3">
                                        <form action="{{ route('device_rfid.approve', $pending->id) }}" method="POST" class="flex flex-wrap items-center gap-2">
                                            @csrf
                                            <input type="text" name="rfid_name" value="{{ $pending->rfid_name }}" required
                                                class="px-3 py-1.5 text-sm border border-amber-300 dark:border-amber-700 rounded bg-white dark:bg-[#121212] dark:text-white focus:outline-none focus:ring-2 focus:ring-amber-500"
                                                placeholder="Contoh: Gerbang Utama">
                                            <button type="submit"
                                                class="bg-green-600 hover:bg-green-700 text-white font-bold py-1.5 px-3 rounded text-xs transition-colors">
                                                <i class="fa-solid fa-check mr-1"></i> Approve & Aktifkan
                                            </button>
                                        </form>
                                    </td>
                                </tr>
                            @endforeach
                        </tbody>
                    </table>
                </div>
            </div>
        @endif

        {{-- TABEL DATA --}}
        <div class="bg-white dark:bg-[#181818] dark:text-white rounded-lg shadow-md overflow-hidden">
            <div class="px-6 py-4 border-b dark:border-[#282828]">
                <h3 class="text-lg font-medium leading-6 text-gray-900 dark:text-white">Daftar Device RFID</h3>
            </div>
            <div class="overflow-x-auto">
                <table class="min-w-full divide-y divide-gray-200 dark:divide-[#282828]">
                    <thead class="bg-gray-100 dark:bg-[#282828]">
                        <tr>
                            <th class="px-4 py-3 text-center text-xs font-bold text-gray-600 dark:text-[#A7A7A7] uppercase tracking-wider">No</th>
                            <th class="px-4 py-3 text-left text-xs font-bold text-gray-600 dark:text-[#A7A7A7] uppercase tracking-wider">Nama Device</th>
                            <th class="px-4 py-3 text-left text-xs font-bold text-gray-600 dark:text-[#A7A7A7] uppercase tracking-wider">Status & Kesehatan</th>
                            <th class="px-4 py-3 text-left text-xs font-bold text-gray-600 dark:text-[#A7A7A7] uppercase tracking-wider">API Key (Token)</th>
                            <th class="px-4 py-3 text-center text-xs font-bold text-gray-600 dark:text-[#A7A7A7] uppercase tracking-wider">Aksi</th>
                        </tr>
                    </thead>
                    <tbody class="bg-white dark:bg-[#181818] dark:text-white divide-y divide-gray-200 dark:divide-[#282828]">
                        @php $no = 1; @endphp
                        @if ($data_device_rfid->count() == 0)
                            <tr>
                                <td colspan='5' class='px-4 py-4 text-center text-gray-500 dark:text-[#A7A7A7]'>Belum ada device terdaftar.</td>
                            </tr>
                        @else
                            @foreach ($data_device_rfid as $row)
                                @php
                                    $health = $row->effective_health_status;
                                    $badgeClass = match($health) {
                                        'online' => 'bg-green-100 text-green-800 dark:bg-green-900/40 dark:text-green-300',
                                        'warning' => 'bg-yellow-100 text-yellow-800 dark:bg-yellow-900/40 dark:text-yellow-300',
                                        'error' => 'bg-red-100 text-red-800 dark:bg-red-900/40 dark:text-red-300',
                                        default => 'bg-gray-200 text-gray-700 dark:bg-gray-800 dark:text-gray-300',
                                    };
                                    $lastPing = $row->last_heartbeat ?? $row->last_seen;
                                @endphp
                                <tr class="hover:bg-gray-50 dark:hover:bg-[#282828] dark:bg-[#121212] {{ isset($device_rfid_edit) && $device_rfid_edit->id == $row->id ? 'bg-blue-50' : '' }}">
                                    <td class="px-4 py-3 whitespace-nowrap text-sm text-gray-700 dark:text-gray-200 text-center">
                                        {{ $no++ }}
                                    </td>
                                    <td class="px-4 py-3 whitespace-nowrap text-sm font-medium text-gray-900 dark:text-white">
                                        <div>{{ $row->rfid_name }}</div>
                                        @if ($row->mac_address)
                                            <div class="text-xs font-mono text-gray-400">{{ $row->mac_address }}</div>
                                        @endif
                                        @if ($row->status === 'disabled')
                                            <span class="inline-block mt-1 px-2 py-0.5 text-[10px] font-bold rounded bg-red-600 text-white">NONAKTIF</span>
                                        @endif
                                    </td>
                                    <td class="px-4 py-3 text-xs">
                                        <div class="flex items-center gap-2 mb-1">
                                            <span class="px-2 py-0.5 rounded-full font-bold uppercase text-[11px] {{ $badgeClass }}">
                                                {{ $health }}
                                            </span>
                                            @if ($row->firmware_version)
                                                <span class="font-mono text-gray-500 dark:text-gray-400">v{{ $row->firmware_version }}</span>
                                            @endif
                                        </div>
                                        <div class="text-gray-500 dark:text-gray-400 space-y-0.5">
                                            <div>
                                                RFID: {!! $row->rfid_ok ? '<span class="text-green-600 font-semibold">OK</span>' : '<span class="text-red-600 font-bold">ERROR</span>' !!}
                                                | RTC: {!! $row->rtc_ok ? '<span class="text-green-600 font-semibold">OK</span>' : '<span class="text-amber-600 font-bold">ERR</span>' !!}
                                                @if (!is_null($row->wifi_rssi))
                                                    | WiFi: <span class="font-mono">{{ $row->wifi_rssi }} dBm</span>
                                                @endif
                                            </div>
                                            <div>
                                                Antrean Offline: <span class="font-semibold">{{ $row->offline_pending_count ?? 0 }}</span>
                                                | Ping: {{ $lastPing ? $lastPing->diffForHumans() : 'Belum pernah' }}
                                            </div>
                                        </div>
                                    </td>
                                    <td class="px-4 py-3 whitespace-nowrap text-sm font-mono text-gray-600 dark:text-[#A7A7A7] rounded select-all">
                                        <div class="flex items-center gap-2">
                                            <code class="bg-gray-100 dark:bg-[#282828] px-2 py-1 rounded text-gray-600 dark:text-[#A7A7A7] font-mono text-xs select-all border border-gray-200 dark:border-[#282828]">
                                                {{ $row->api_key }}
                                            </code>
                                            <button type="button" onclick="copyToClipboard('{{ $row->api_key }}', this)"
                                                class="text-gray-400 hover:text-blue-600 transition-colors p-1 rounded focus:outline-none"
                                                title="Salin API Key">
                                                <i class="fa-regular fa-copy text-lg"></i>
                                            </button>
                                        </div>
                                    </td>
                                    <td class="px-4 py-3 whitespace-nowrap text-sm text-center">
                                        <div class="flex flex-wrap items-center justify-center gap-1">
                                            {{-- Edit --}}
                                            <a href="{{ route('device_rfid.edit', $row->id) }}"
                                                class="inline-block bg-yellow-500 hover:bg-yellow-600 text-white font-bold py-1.5 px-2.5 rounded text-xs transition-colors"
                                                title="Edit Nama">
                                                <i class="fa-solid fa-pen-to-square"></i>
                                            </a>

                                            {{-- Toggle Aktif/Nonaktif --}}
                                            <form action="{{ route('device_rfid.toggle_status', $row->id) }}" method="POST" class="inline-block">
                                                @csrf
                                                <button type="submit"
                                                    class="{{ $row->status === 'active' ? 'bg-gray-600 hover:bg-gray-700' : 'bg-green-600 hover:bg-green-700' }} text-white font-bold py-1.5 px-2.5 rounded text-xs transition-colors"
                                                    title="{{ $row->status === 'active' ? 'Nonaktifkan Device' : 'Aktifkan Device' }}">
                                                    <i class="fa-solid {{ $row->status === 'active' ? 'fa-ban' : 'fa-power-off' }}"></i>
                                                </button>
                                            </form>

                                            {{-- Reboot --}}
                                            <form action="{{ route('device_rfid.command', $row->id) }}" method="POST" class="inline-block"
                                                onsubmit="return confirm('Kirim perintah reboot ke {{ $row->rfid_name }}?');">
                                                @csrf
                                                <input type="hidden" name="command" value="reboot">
                                                <button type="submit"
                                                    class="bg-indigo-600 hover:bg-indigo-700 text-white font-bold py-1.5 px-2.5 rounded text-xs transition-colors"
                                                    title="Reboot Jarak Jauh">
                                                    <i class="fa-solid fa-rotate-right"></i>
                                                </button>
                                            </form>

                                            {{-- Push OTA --}}
                                            <button type="button"
                                                onclick="openOtaModal({{ $row->id }}, '{{ addslashes($row->rfid_name) }}', '{{ $row->ota_target_version }}', '{{ $row->ota_url }}')"
                                                class="bg-cyan-600 hover:bg-cyan-700 text-white font-bold py-1.5 px-2.5 rounded text-xs transition-colors"
                                                title="Update Firmware OTA">
                                                <i class="fa-solid fa-cloud-arrow-up"></i>
                                            </button>

                                            {{-- Hapus --}}
                                            <form action="{{ route('device_rfid.destroy', $row->id) }}" method="POST"
                                                class="inline-block"
                                                onsubmit="return confirm('Yakin hapus device {{ $row->rfid_name }}?');">
                                                @csrf
                                                @method('DELETE')
                                                <button type="submit"
                                                    class="bg-red-600 hover:bg-red-700 text-white font-bold py-1.5 px-2.5 rounded text-xs transition-colors"
                                                    title="Hapus Device">
                                                    <i class="fa-solid fa-trash"></i>
                                                </button>
                                            </form>
                                        </div>
                                    </td>
                                </tr>
                            @endforeach
                        @endif
                    </tbody>
                </table>
            </div>
        </div>
    </div>

    {{-- MODAL OTA UPDATE --}}
    <div id="otaModal" class="hidden fixed inset-0 z-50 bg-black/50 flex items-center justify-center p-4">
        <div class="bg-white dark:bg-[#181818] dark:text-white rounded-lg shadow-xl max-w-md w-full p-6">
            <div class="flex justify-between items-center mb-4">
                <h3 class="text-lg font-bold">Update Firmware OTA</h3>
                <button type="button" onclick="closeOtaModal()" class="text-gray-400 hover:text-gray-600">
                    <i class="fa-solid fa-xmark text-lg"></i>
                </button>
            </div>
            <p class="text-sm text-gray-600 dark:text-gray-300 mb-4">Target Device: <strong id="otaDeviceName"></strong></p>
            <form id="otaForm" method="POST" action="">
                @csrf
                <div class="mb-4">
                    <label class="block text-sm font-medium mb-1">Versi Firmware Target</label>
                    <input type="text" name="ota_target_version" id="otaVersion" required placeholder="Contoh: 2.1.0"
                        class="w-full px-3 py-2 border border-gray-300 dark:border-[#333333] rounded-md dark:bg-[#121212] text-sm">
                </div>
                <div class="mb-4">
                    <label class="block text-sm font-medium mb-1">URL File Binary (.bin)</label>
                    <input type="url" name="ota_url" id="otaUrl" required placeholder="https://domain.com/firmware/v2.1.0.bin"
                        class="w-full px-3 py-2 border border-gray-300 dark:border-[#333333] rounded-md dark:bg-[#121212] text-sm">
                </div>
                <div class="flex justify-end gap-2">
                    <button type="button" onclick="closeOtaModal()" class="px-4 py-2 text-sm rounded bg-gray-200 dark:bg-[#282828] text-gray-700 dark:text-gray-200">Batal</button>
                    <button type="submit" class="px-4 py-2 text-sm rounded bg-cyan-600 hover:bg-cyan-700 text-white font-bold">Jadwalkan OTA</button>
                </div>
            </form>
        </div>
    </div>

    <script>
        function openOtaModal(id, name, version, url) {
            document.getElementById('otaForm').action = '/device_rfid/' + id + '/ota';
            document.getElementById('otaDeviceName').innerText = name;
            document.getElementById('otaVersion').value = version || '';
            document.getElementById('otaUrl').value = url || '';
            document.getElementById('otaModal').classList.remove('hidden');
        }

        function closeOtaModal() {
            document.getElementById('otaModal').classList.add('hidden');
        }
    </script>

    <script>
        function copyToClipboard(text, button) {
            // Menyalin teks ke clipboard
            navigator.clipboard.writeText(text).then(() => {
                // 1. Simpan icon asli (fa-copy)
                const originalIcon = '<i class="fa-regular fa-copy text-lg"></i>';

                // 2. Ubah icon menjadi Ceklis Hijau (fa-check)
                button.innerHTML = '<i class="fa-solid fa-check text-green-600 text-lg"></i>';

                // 3. Kembalikan ke icon asli setelah 2 detik
                setTimeout(() => {
                    button.innerHTML = originalIcon;
                }, 2000);

            }).catch(err => {
                console.error('Gagal menyalin: ', err);
                alert('Gagal menyalin API Key.');
            });
        }
    </script>

@endsection

// Pemantau kinerja: mencatat jarak antarframe, mencari lonjakan dan penghambatnya, dan memutuskan kapan pemain perlu diberi saran.
// Hanya hitungan, tanpa three.js dan DOM, jadi bisa diuji di Node. Tidak ada objek baru per frame, supaya pemantaunya sendiri tidak membebani.
const KEEP = 240, WINDOW = 2000, HEAP_EVERY = 30000, MEGA = 1048576;
export const CAUSES = ['shader', 'loading', 'script', 'graphics'];

export function makeMonitor({ target = 1000 / 60, slow = 1000 / 50 } = {}) {
  const frames = new Float32Array(KEEP), sorted = new Float32Array(KEEP), counts = { shader: 0, loading: 0, script: 0, graphics: 0 }, heaps = [], visits = new Map();
  let at = 0, filled = 0, meanMs = target, cpuMs = 0, gpuMs = 0, programs = -1, sum = 0, seen = 0, badWindows = 0, goodWindows = 0, lowest = Infinity, heapClock = 0, last = null, leak = '';
  const api = {
    // Setelan baru: penilaian dimulai lagi. Hitungan lonjakan tetap.
    settle() { sum = seen = badWindows = goodWindows = 0; visits.clear(); },
    // ms jarak antarframe, cpu waktu JavaScript, gpu waktu kartu grafis atau 0 bila tidak terbaca, program jumlah shader, busy sedang menyiapkan level.
    // Mengembalikan penyebabnya bila frame ini lonjakan, atau string kosong.
    frame(ms, cpu, gpu, program, busy) {
      const born = programs >= 0 && program > programs; programs = program;
      if (!(ms > 0) || ms > 2000) return ''; // tab baru dibuka lagi
      const usual = meanMs; frames[at] = ms; at = (at + 1) % KEEP; filled = Math.min(KEEP, filled + 1);
      cpuMs += (cpu - cpuMs) * 0.06; if (gpu > 0) gpuMs = gpu; meanMs += (Math.min(ms, usual * 4) - meanMs) * 0.06;
      if (!busy) { sum += ms; seen++; if (sum >= WINDOW) { if (sum / seen > slow) { badWindows++; goodWindows = 0; } else { goodWindows++; badWindows = 0; } sum = seen = 0; } }
      if (filled < 30 || ms < Math.max(40, usual * 2.2)) return '';
      last = born ? 'shader' : busy ? 'loading' : cpu > ms * 0.5 ? 'script' : 'graphics'; counts[last]++; return last;
    },
    // Memori JavaScript naik turun karena pembersihan; yang dilihat titik terendah tiap setengah menit. Naik enam kali berturut-turut berarti bocor.
    heap(bytes, ms) {
      if (!(bytes > 0)) return; lowest = Math.min(lowest, bytes); heapClock += ms; if (heapClock < HEAP_EVERY) return;
      heaps.push(lowest); if (heaps.length > 7) heaps.shift(); lowest = Infinity; heapClock = 0;
      const rising = heaps.length === 7 && heaps.every((v, i) => !i || v > heaps[i - 1]); if (rising && heaps[6] - heaps[0] > 40 * MEGA) leak = 'ram'; else if (leak === 'ram') leak = '';
    },
    // Jumlah bentuk dan tekstur di kartu grafis setiap kali satu level selesai dipasang. Level yang sama harus kembali ke jumlah yang sama.
    level(id, objects) {
      const past = visits.get(id); if (!past) { visits.set(id, { first: objects, over: 0 }); return; }
      past.over = objects > past.first * 1.15 ? past.over + 1 : 0; if (past.over >= 2) leak = 'vram'; else if (leak === 'vram') leak = '';
    },
    // Kartu grafis, prosesor, atau tidak keduanya: layar 30 Hz dan mode hemat daya membatasi lajunya sendiri. '' berarti lancar.
    get bottleneck() {
      if (meanMs <= slow) return '';
      if (cpuMs > meanMs * 0.6) return 'cpu';
      return gpuMs > 0 && gpuMs < meanMs * 0.6 ? 'limit' : 'gpu';
    },
    get struggling() { return badWindows >= 3; }, get strained() { return badWindows >= 1; }, get easy() { return goodWindows >= 5; },
    get leak() { return leak; }, get spikes() { return counts.shader + counts.loading + counts.script + counts.graphics; }, get last() { return last; }, counts,
    // Diurutkan hanya ketika dibaca, dua kali per detik.
    read() {
      for (let i = 0; i < filled; i++) sorted[i] = frames[i]; const s = sorted.subarray(0, filled).sort(), q = (k) => (filled ? s[Math.min(filled - 1, Math.floor(filled * k))] : target);
      let total = 0; for (let i = 0; i < filled; i++) total += s[i]; const mean = filled ? total / filled : target;
      return { fps: 1000 / mean, mean, p95: q(0.95), p99: q(0.99), worst: q(1), cpu: cpuMs, gpu: gpuMs };
    },
  };
  return api;
}

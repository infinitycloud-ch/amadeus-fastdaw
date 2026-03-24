#!/usr/bin/env python3
"""
generate_silence.py
Génère silence.wav pour tests FastDAW Sprint 2
Format: 44.1kHz mono 16-bit PCM, 1 seconde
"""

import struct

def write_wav_header(f, num_channels, sample_rate, bits_per_sample, num_samples):
    """Écrit header WAV PCM standard"""
    byte_rate = sample_rate * num_channels * bits_per_sample // 8
    block_align = num_channels * bits_per_sample // 8
    data_size = num_samples * num_channels * bits_per_sample // 8
    file_size = 36 + data_size

    # RIFF header
    f.write(b'RIFF')
    f.write(struct.pack('<I', file_size))
    f.write(b'WAVE')

    # fmt chunk
    f.write(b'fmt ')
    f.write(struct.pack('<I', 16))  # fmt chunk size
    f.write(struct.pack('<H', 1))   # audio format (1 = PCM)
    f.write(struct.pack('<H', num_channels))
    f.write(struct.pack('<I', sample_rate))
    f.write(struct.pack('<I', byte_rate))
    f.write(struct.pack('<H', block_align))
    f.write(struct.pack('<H', bits_per_sample))

    # data chunk
    f.write(b'data')
    f.write(struct.pack('<I', data_size))

def generate_silence(filename, duration=1.0, sample_rate=44100):
    """Génère fichier WAV de silence"""
    num_channels = 1  # mono
    bits_per_sample = 16
    num_samples = int(duration * sample_rate)

    with open(filename, 'wb') as f:
        write_wav_header(f, num_channels, sample_rate, bits_per_sample, num_samples)

        # Écrit silence (tous les samples = 0)
        silence_data = b'\x00\x00' * num_samples  # 16-bit = 2 bytes par sample
        f.write(silence_data)

    print(f"✅ {filename} créé:")
    print(f"   Format: {sample_rate} Hz, {num_channels} canal(aux), {bits_per_sample}-bit PCM")
    print(f"   Durée: {duration} secondes ({num_samples} samples)")
    print(f"   Taille: {44 + num_samples * 2} bytes")

if __name__ == '__main__':
    # Génère silence 48 kHz (nouveau standard projet)
    generate_silence('silence_48k.wav', duration=1.0, sample_rate=48000)

    # Conserve aussi silence 44.1 kHz pour compatibilité
    generate_silence('silence.wav', duration=1.0, sample_rate=44100)

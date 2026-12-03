//! Pure Internet (RFC 1071) ones'-complement checksum calculation.

/// Compute the 16-bit Internet checksum over `data` using native-endian
/// 16-bit word accumulation (matching x86/i486 unaligned reads).
pub fn inet_cksum_slice(data: &[u8]) -> u16 {
    let mut sum: u32 = 0;
    let mut chunks = data.chunks_exact(2);
    for pair in &mut chunks {
        sum += u16::from_ne_bytes([pair[0], pair[1]]) as u32;
    }
    if let Some(&last) = chunks.remainder().first() {
        sum += last as u32;
    }
    sum = (sum >> 16) + (sum & 0xffff);
    sum += sum >> 16;
    (!sum) as u16
}

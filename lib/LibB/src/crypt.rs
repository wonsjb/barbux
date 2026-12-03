//! Pure byte-slice password obfuscation matching LibB `crypt()`.

/// Obfuscate up to the first 16 bytes of `buf` in place using Barbux's
/// `/etc/passwd` hash permutation.
pub fn crypt_bytes(buf: &mut [u8]) {
    const CODES: &[u8; 52] = b"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    let mut copystr: [i8; 16] = [27, 0, 17, 1, 20, 23, 42, 20, 11, 4, 25, 26, 31, 14, 13, 3];
    let len = buf.len().min(16);
    for _ in 0..29 {
        for j in 0..len {
            let prod = (copystr[j] as i32).wrapping_mul((buf[j] as i8) as i32);
            copystr[j] = (prod % 52) as i8;
        }
    }
    for i in 0..len {
        let idx = copystr[i].rem_euclid(52) as usize;
        buf[i] = CODES[idx];
    }
}

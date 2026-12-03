//! Pure VFAT math, MS-DOS timestamp decoding, and 8.3 checksum helpers.

/// Return `log2(x)` when `x` is a non-zero power of two, or `-1` otherwise.
pub fn fat_log2(mut x: u32) -> i32 {
    if x == 0 {
        return -1;
    }
    let mut i = 0;
    while (x & 1) == 0 {
        x >>= 1;
        i += 1;
    }
    if x != 1 {
        return -1;
    }
    i
}

/// Decode an MS-DOS 16-bit time field into `(hours, minutes, seconds)`.
pub fn decode_fat_time(t: u16) -> (u8, u8, u8) {
    (
        ((t >> 11) & 0x1f) as u8,
        ((t >> 5) & 0x3f) as u8,
        ((t & 0x1f) * 2) as u8,
    )
}

/// Decode an MS-DOS 16-bit date field into `(day, month, year)`.
/// Zero dates map to `(19, 2, 1981)`.
pub fn decode_fat_date(d: u16) -> (u8, u8, i32) {
    if d == 0 {
        return (19, 2, 1981);
    }
    (
        (d & 0x1f) as u8,
        ((d >> 5) & 0x0f) as u8,
        1980 + ((d >> 9) & 0x7f) as i32,
    )
}

/// Compute the VFAT long-filename checksum over an 11-byte 8.3 short directory entry name.
pub fn lfn_short_checksum(short_name: &[u8; 11]) -> u8 {
    let mut sum: u8 = 0;
    for &b in short_name.iter() {
        sum = sum.rotate_right(1).wrapping_add(b);
    }
    sum
}

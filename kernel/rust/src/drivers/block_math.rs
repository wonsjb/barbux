//! Pure block/byte offset decomposition for block device transfers.

/// Result of decomposing a byte transfer on a block device into block and byte counts.
#[derive(Debug, Copy, Clone, PartialEq, Eq)]
pub struct BlockOffsetPlan {
    pub block_offset: i32,
    pub byte_offset: i32,
    pub block_number: i32,
    pub last_byte_size: i32,
}

/// Decompose a `(block_offset, byte_offset, byte_size)` I/O request against `blk_size`
/// (with `blk_size == 1 << blk_bits`). Zero `blk_size` returns zeroed transfer counts.
pub fn compute_block_offset_pure(
    block_offset: i32,
    byte_offset: i32,
    byte_size: i32,
    blk_size: u32,
    blk_bits: i32,
) -> BlockOffsetPlan {
    if blk_size == 0 {
        return BlockOffsetPlan {
            block_offset,
            byte_offset: 0,
            block_number: 0,
            last_byte_size: 0,
        };
    }

    let bs = blk_size as i32;
    let a_byte_offset = byte_offset % bs;
    let a_block_offset = block_offset + (byte_offset >> blk_bits);
    let a_last_byte_size: i32;
    let a_block_number: i32;

    if a_byte_offset == 0 {
        a_last_byte_size = byte_size % bs;
        a_block_number = byte_size >> blk_bits;
    } else if byte_size < (bs - a_byte_offset) {
        a_last_byte_size = byte_size;
        a_block_number = 0;
    } else {
        let rem = byte_size - (bs - a_byte_offset);
        a_last_byte_size = rem % bs;
        a_block_number = rem >> blk_bits;
    }

    BlockOffsetPlan {
        block_offset: a_block_offset,
        byte_offset: a_byte_offset,
        block_number: a_block_number,
        last_byte_size: a_last_byte_size,
    }
}

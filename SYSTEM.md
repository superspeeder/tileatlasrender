# Atlas Builder

## Steps

1. Collect all source paths (if necessary, we can also do this lazily but for now we're going to hope that this isn't
   too bad to just hold them all in memory).
2. Setup Vulkan context and match configurations to hardware limits when necessary.
3. Stream images from source directory and copy them into atlases.
4. Save atlases to disk.

> Note: Steps 3 and 4 will be happening concurrently (but 4 will incrementally depend on 3).

## Vulkan Context Requirements

**API Version:** Wants 1.4, Accepts 1.3

**Wanted Extensions:** `VK_KHR_copy_memory_indirect`, `VK_KHR_device_address_commands`, `VK_EXT_multi_draw`

**Wanted Features:** Sparse residency (so we can render the entire output image as one image and just stream in and out
the actual memory for it, may need to check if my understanding is correct of this feature).

**Queue Management:**

Get as many queues within the main graphics family as possible to be used for rendering textures onto atlases.
Get as many queues within dedicated transfer hardware as possible to be used for uploading 2d texture arrays containing
source images.

## Upload/Render Process

Some threads are doing uploads, others are doing renders.
Upload threads will take an unused image array from the pool and populate it (upload several images at once to reduce
bridge crossings).
Then, render threads will take populated image arrays and render to an atlas.


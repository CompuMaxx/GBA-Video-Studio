import numpy as np
from numba import jit

@jit(nopython=True, cache=True)
def floyd_steinberg_jit(img):
    """
    Numba JIT-optimized Floyd-Steinberg dithering with serpentine scan.
    img: H x W x 3 float32 array (BGR)
    """
    h, w, c = img.shape
    
    for y in range(h):
        # Serpentine scan: even rows left-to-right, odd rows right-to-left
        if y % 2 == 0:
            for x in range(w):
                for channel in range(c):
                    old_pixel = img[y, x, channel]
                    
                    # Quantize to RGB555 precision
                    new_pixel = np.float32((round(old_pixel) >> 3) << 3)
                    img[y, x, channel] = new_pixel
                    
                    quant_error = old_pixel - new_pixel
                    
                    # Diffuse error (left-to-right)
                    if x + 1 < w:
                        img[y, x + 1, channel] += quant_error * 0.4375   # right (7/16)
                    if y + 1 < h:
                        if x > 0:
                            img[y + 1, x - 1, channel] += quant_error * 0.1875  # bottom-left (3/16)
                        img[y + 1, x, channel] += quant_error * 0.3125           # bottom (5/16)
                        if x + 1 < w:
                            img[y + 1, x + 1, channel] += quant_error * 0.0625  # bottom-right (1/16)
        else:
            for x in range(w - 1, -1, -1):
                for channel in range(c):
                    old_pixel = img[y, x, channel]
                    
                    new_pixel = np.float32((round(old_pixel) >> 3) << 3)
                    img[y, x, channel] = new_pixel
                    
                    quant_error = old_pixel - new_pixel
                    
                    # Diffuse error (right-to-left)
                    if x - 1 >= 0:
                        img[y, x - 1, channel] += quant_error * 0.4375   # left (7/16)
                    if y + 1 < h:
                        if x + 1 < w:
                            img[y + 1, x + 1, channel] += quant_error * 0.1875  # bottom-right (3/16)
                        img[y + 1, x, channel] += quant_error * 0.3125           # bottom (5/16)
                        if x - 1 >= 0:
                            img[y + 1, x - 1, channel] += quant_error * 0.0625  # bottom-left (1/16)
                        
    return img

def apply_dither_optimized(image_bgr: np.ndarray) -> np.ndarray:
    """
    Apply optimized Floyd-Steinberg dithering targeting RGB555 precision.
    image_bgr: H x W x 3 uint8
    Returns: H x W x 3 uint8 with dithering applied
    """
    img = image_bgr.astype(np.float32)
    img = floyd_steinberg_jit(img)
    img = np.clip(img, 0, 255).astype(np.uint8)
    return img

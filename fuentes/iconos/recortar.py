# Recorta cada ícono de la hoja y le saca el fondo (lavanda claro) dejando transparencia con bordes suaves.
import cv2, numpy as np, json, sys
from scipy import ndimage as ndi
im = cv2.imread('hoja_original.jpg')  # BGR
CAJAS = json.load(open('cajas.json'))
def recortar(k, b, tol=5, pad=6, rellenar=False, circulos=(), rects=()):
    x0, y0, x1, y1 = b
    c = im[y0:y1, x0:x1].copy()
    h, w = c.shape[:2]
    lab = cv2.cvtColor(c, cv2.COLOR_BGR2LAB).astype(np.float32)
    # fondo: relleno desde todo el borde, con rango flotante (sigue el degradé suave del fondo y frena en los contornos)
    mask = np.zeros((h + 2, w + 2), np.uint8)
    flags = 4 | (255 << 8) | cv2.FLOODFILL_MASK_ONLY
    blur = cv2.GaussianBlur(c, (3, 3), 0)
    claro = lab[..., 0] > 200   # solo arrancar desde píxeles claros del borde
    for x in range(0, w, 3):
        for y in (0, h - 1):
            if claro[y, x] and mask[y + 1, x + 1] == 0: cv2.floodFill(blur, mask, (x, y), 0, (tol,) * 3, (tol,) * 3, flags)
    for y in range(0, h, 3):
        for x in (0, w - 1):
            if claro[y, x] and mask[y + 1, x + 1] == 0: cv2.floodFill(blur, mask, (x, y), 0, (tol,) * 3, (tol,) * 3, flags)
    fondo = mask[1:-1, 1:-1] > 0
    # color del fondo en cada lugar: el del fondo más cercano
    idx = ndi.distance_transform_edt(fondo == 0, return_distances=False, return_indices=True) if fondo.any() else None
    bgc = c[idx[0], idx[1]].astype(np.float32) if idx is not None else np.full_like(c, 245, np.float32)
    bgc = cv2.GaussianBlur(bgc, (9, 9), 0)
    # alfa: 0 en el fondo; en una franja de 2 px hacia adentro, según cuánto se aparta del color del fondo
    dentro = ~fondo
    dist_in = ndi.distance_transform_edt(dentro)
    dif = np.linalg.norm(c.astype(np.float32) - bgc, axis=2)
    a_borde = np.clip(dif / 60.0, 0, 1)
    alfa = np.where(fondo, 0.0, np.where(dist_in <= 2.0, np.maximum(a_borde, 0.0), 1.0))
    alfa = cv2.GaussianBlur(alfa.astype(np.float32), (3, 3), 0.6)
    alfa[fondo & (cv2.dilate(dentro.astype(np.uint8), np.ones((3, 3))) == 0)] = 0
    # sacar el tinte del fondo en los bordes semitransparentes
    a3 = np.maximum(alfa[..., None], 1e-3)
    col = np.clip((c.astype(np.float32) - (1 - a3) * bgc) / a3, 0, 255)
    col = np.where(alfa[..., None] > 0.98, c.astype(np.float32), col)
    rgba = np.dstack([col[..., ::-1], alfa * 255]).astype(np.uint8)
    # quedarse con la parte más grande (y las que estén cerca), sin manchitas sueltas
    lab_, n = ndi.label(rgba[..., 3] > 76)
    if n > 1:
        tam = ndi.sum(np.ones_like(alfa), lab_, range(1, n + 1))
        keep = np.isin(lab_, [i + 1 for i, t in enumerate(tam) if t >= max(40, 0.01 * tam.max())])
        keep = cv2.dilate(keep.astype(np.uint8), np.ones((5, 5))) > 0
        rgba[..., 3] = np.where(keep, rgba[..., 3], 0)
    orig = np.dstack([c[..., ::-1], np.full((h, w), 255, np.uint8)])
    if rellenar:   # partes blancas encerradas (el papel del calendario): se recuperan tal cual
        fg = alfa > 0.5
        cerr = ndi.binary_closing(fg, structure=np.ones((7, 7)), iterations=1)
        lleno = ndi.binary_fill_holes(cerr) & ~ndi.binary_dilation(~ndi.binary_fill_holes(cerr), iterations=1)
        rec = lleno & (alfa < 0.99)
        rgba[rec] = orig[rec]
    yy, xx = np.mgrid[0:h, 0:w]
    for (cx, cy, r) in circulos:   # la bocha: un círculo, con borde suave
        d = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2)
        a = np.clip(r + 0.5 - d, 0, 1)
        m = a > 0
        nueva = np.maximum(rgba[..., 3] / 255.0, a)
        rgba[m, :3] = np.where((a[m] >= rgba[m, 3] / 255.0)[:, None], orig[m, :3], rgba[m, :3])
        rgba[..., 3] = (nueva * 255).astype(np.uint8)
    for (rx0, ry0, rx1, ry1, rr) in rects:   # zonas que son del dibujo aunque sean blancas (el papel del calendario)
        qx = np.clip(xx, rx0 + rr, rx1 - rr); qy = np.clip(yy, ry0 + rr, ry1 - rr)
        d = np.sqrt((xx - qx) ** 2 + (yy - qy) ** 2)
        a = np.clip(rr + 0.5 - d, 0, 1)
        sube = a > rgba[..., 3] / 255.0
        rgba[sube, :3] = orig[sube, :3]
        rgba[..., 3] = np.maximum(rgba[..., 3], (a * 255).astype(np.uint8))
    ys, xs = np.where(rgba[..., 3] > 8)
    rgba = rgba[max(0, ys.min() - pad):ys.max() + pad + 1, max(0, xs.min() - pad):xs.max() + pad + 1]
    return rgba
if __name__ == '__main__':
    from PIL import Image
    tol = int(sys.argv[1]) if len(sys.argv) > 1 else 5
    out = {}
    OPC = {'admin': {'rects': [(15, 40, 207, 197, 12)], 'circulos': [(202.5, 172.5, 13.5)]}, 'publico': {'circulos': [(144.5, 191.5, 31.0)]}}
    for k, b in CAJAS.items():
        r = recortar(k, b, tol, **OPC.get(k, {}))
        Image.fromarray(r, 'RGBA').save(f'r_{k}.png'); out[k] = r.shape[:2]
    print(out)

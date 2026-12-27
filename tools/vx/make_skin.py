# Nocturne VX-3 skin: the validated photo version (rack v3, made by Gemini from the plugin mock-up) warped into the
# plugin's design units (660 x 352, background 2x), with every moving part removed so the plugin can draw it live:
# value read-outs under the knobs, fader caps, COMP/LIMIT lever, MODE switch, POWER rocker, the capture overlay.
# It also measures where each knob's pointer is printed, so the knobs can be turned from the photo itself.
import os, math, numpy as np, cv2
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
# full-resolution original (1376 x 733) as Gemini made it - the earlier 709 px screen capture made the skin blurry
src = cv2.imread(os.path.join(ROOT, 'design', 'Nocturne VX-3 rack v3 full.png'))
K = 2
M0 = np.float64([[K / 1.075, 0, 0], [0, K / 1.08, K * 5 / 1.08], [0, 0, 1]])   # small capture -> plugin (fitted on the knob centres)
A = np.float64([[1.94610634, 0.00150502885, -2.70882366],                      # small capture -> full image (ORB + RANSAC)
                [-0.000963861086, 1.94046721, 2.63467426], [0, 0, 1]])
M = (M0 @ np.linalg.inv(A))[:2].astype(np.float32)
img = cv2.warpAffine(src, M, (660 * K, 352 * K), flags=cv2.INTER_LANCZOS4, borderMode=cv2.BORDER_REPLICATE)
H, W = img.shape[:2]
mask = np.zeros((H, W), np.uint8)
def rect(x0, y0, x1, y1): mask[int(y0 * K):int(y1 * K), int(x0 * K):int(x1 * K)] = 255
knobs = {  # name: (x, y, r) in design units - same as Source/UI/LayoutVX.h
    'peak': (63, 233, 13), 'gain': (111, 233, 13), 'tube': (159, 233, 13),
    'emph': (63, 294, 13), 'cmix': (111, 294, 13), 'color': (345, 262, 13.5),
    'type': (397, 233, 14), 'time': (443, 233, 13), 'pre': (489, 233, 13), 'tone': (535, 233, 13),
    'rmix': (397, 294, 13), 'lowcut': (443, 294, 13), 'width': (489, 294, 13), 'duck': (535, 294, 13),
    'out': (595, 120, 14),
}
for n, (x, y, r) in knobs.items():
    if n != 'out': rect(x - 22, y + r + 4, x + 22, y + r + 16.5)          # printed value -> live
for b in range(7):
    x = 206 + 19 * b; rect(x - 7.5, 217, x + 7.5, 316)                     # fader slots + caps -> live
rect(150, 286, 168, 303)                                                    # COMP/LIMIT lever -> live
angles = { 'peak': 54.0, 'gain': -30.0, 'tube': -54.0, 'emph': 0.0, 'cmix': 135.0, 'color': -40.5, 'type': -135.0,
           'time': -4.0, 'pre': -27.0, 'tone': 13.5, 'rmix': -59.4, 'lowcut': -15.4, 'width': 13.5, 'duck': -94.5, 'out': 45.0 }
# printed knob pointers -> removed (the knob body and its lighting stay still, the plugin draws the pointer live):
# inside each knob cap the pointer is the only bright stroke
lum = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
yy, xx = np.mgrid[0:H, 0:W]
for n, (x, y, r) in knobs.items():
    cap = (xx - x * K) ** 2 + (yy - y * K) ** 2 <= (r * 1.06 * K) ** 2
    m = (cap & (lum > 118)).astype(np.uint8) * 255
    ray = np.zeros((H, W), np.uint8); t = math.radians(angles[n])                  # the pointer tip can poke past the cap
    cv2.line(ray, (int(x * K), int(y * K)), (int((x + 1.15 * r * math.sin(t)) * K), int((y - 1.15 * r * math.cos(t)) * K)), 255, 5)
    m |= ((ray > 0) & (lum > 85)).astype(np.uint8) * 255
    da = (np.degrees(np.arctan2(xx - x * K, -(yy - y * K))) - angles[n] + 180) % 360 - 180   # sector around the printed angle
    m |= (cap & (np.abs(da) < 25) & (lum > 88)).astype(np.uint8) * 255
    m = cv2.dilate(m, np.ones((5, 5), np.uint8))
    mask |= m
img = cv2.inpaint(img, mask, 5, cv2.INPAINT_TELEA)
# the two big areas (MODE switch + legends, POWER label/LED/rocker) are refilled with the panel's own grain instead of
# inpainting, which smears the nearby frame line into a light ghost
rng = np.random.default_rng(7)
def refill(x0, y0, x1, y1):
    X0, Y0, X1, Y1 = int(x0 * K), int(y0 * K), int(x1 * K), int(y1 * K)
    ring = np.concatenate([img[Y0 - 4:Y0, X0:X1].reshape(-1, 3), img[Y1:Y1 + 4, X0:X1].reshape(-1, 3),
                           img[Y0:Y1, X0 - 4:X0].reshape(-1, 3)]).astype(np.float32)   # right side = frame line, left out
    lum = ring.mean(1); ring = ring[lum <= np.percentile(lum, 70)]                      # drop text / line pixels
    mu = np.median(ring, 0); sd = np.median(np.abs(ring - mu), 0) * 1.2
    n = rng.standard_normal((Y1 - Y0, X1 - X0)).astype(np.float32)
    n = cv2.GaussianBlur(n, (0, 0), 0.6); n /= max(1e-6, n.std())
    fill = np.clip(mu + n[..., None] * sd, 0, 255)
    a = np.zeros((Y1 - Y0, X1 - X0), np.float32); a[3:-3, 3:-3] = 1; a = cv2.GaussianBlur(a, (0, 0), 1.2)[..., None]
    img[Y0:Y1, X0:X1] = (fill * a + img[Y0:Y1, X0:X1] * (1 - a)).astype(np.uint8)
refill(552.5, 220, 597, 307)                              # MODE switch + legends -> live
refill(601.5, 216, 628, 302)                            # POWER label, LED, rocker -> live
# pointer angle printed on each knob (0 = up, clockwise, degrees): the photo was made from the plugin mock-up, so the
# pointers sit where the mock-up drew them (sweep -135..+135). Automatic detection was checked and is less reliable
# (the knob highlights fool it), so the mock-up values are used.

blur = cv2.GaussianBlur(img, (0, 0), 0.8)
img = cv2.addWeighted(img, 1.25, blur, -0.25, 0)
cv2.imwrite(os.path.join(ROOT, 'Assets', 'vx_bg.jpg'), img, [cv2.IMWRITE_JPEG_QUALITY, 96, cv2.IMWRITE_JPEG_SAMPLING_FACTOR, cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
order = ['peak', 'gain', 'tube', 'emph', 'cmix', 'color', 'type', 'time', 'pre', 'tone', 'rmix', 'lowcut', 'width', 'duck', 'out']
with open(os.path.join(ROOT, 'Source', 'UI', 'KnobAngles.h'), 'w') as fh:
    fh.write('#pragma once\n// generated by tools/vx/make_skin.py: pointer angle printed on each knob of the photo (deg, 0 = up, clockwise)\n')
    fh.write('namespace bakedAngle\n{\n')
    for n in order: fh.write('constexpr float %s = %.1ff;\n' % (n, angles[n]))
    fh.write('}\n')
print({n: round(angles[n], 1) for n in order})

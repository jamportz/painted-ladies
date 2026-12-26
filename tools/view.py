"""view.py name ... : develop renders from viewpoints that no photograph has, with the same tone curve and exposure as the matched view."""
import sys, cv2
from develop import picture
if __name__ == "__main__":
    for t in sys.argv[1:]: im = picture(t, "A"); cv2.imwrite(f"/tmp/{t}.png", im); print(t, im.shape, "mean", im.mean((0, 1))[::-1].round(0))

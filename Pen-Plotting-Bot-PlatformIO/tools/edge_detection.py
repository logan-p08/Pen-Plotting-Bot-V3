"""Kyle Pacheco | Edge Detection """

from pathlib import Path
import cv2 as cv
import numpy as np

def detect_edges(img_file):
    img = cv.imread(img_file,cv.IMREAD_GRAYSCALE)
    if img is None:
        raise ValueError(f"Could not read image: {img_file}")

    blur = cv.GaussianBlur(img,(5,5),0)

    canny = cv.Canny(blur,threshold1=50,threshold2=150)

    rows,cols = np.where(canny == 255)
    pos = list(zip(cols.tolist(), rows.tolist()))

    return pos

def scale_img(points, scale_factor):

    s_pos = []
    for x,y in points:
        scaled_x = int(round(x*scale_factor))
        scaled_y = int(round(y*scale_factor))
        s_pos.append((scaled_x,scaled_y))
    return s_pos

def main():

    pos = (detect_edges(str(Path(__file__).resolve().parents[1] / 'images' / 'anthropic.webp')))
    
    s_pos = scale_img(pos,scale_factor=1)
    print(s_pos)

if __name__ == '__main__':
    main()
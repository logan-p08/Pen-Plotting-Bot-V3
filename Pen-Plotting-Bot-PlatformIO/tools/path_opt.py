import math
from data import two_separate_shapes_coords

def find_path(points):
    shapes = sorter(points)
    final = []
    for shape in shapes:
        if len(shape) < 8:   
            continue
        final.append(smooth(shape))
    for shape in final:
        shape.append(shape[0])
    return final

def split(path,factor = 5):
    if len(path) < 2:
        return path
    gaps =[]
    for i in range(1,len(path)):
        gaps.append(distance(path[i-1],path[i]))
    sorted_gaps = gaps.copy()
    sorted_gaps.sort()
    threshold = sorted_gaps[(len(sorted_gaps)//2)]*factor

    shapes=[]
    current = [path[0]]
    for i in range(1,len(path)):
        if gaps[i-1]>threshold:
            shapes.append(current)
            current = []
        current.append(path[i])
    shapes.append(current)
    return shapes

def smooth(path,factor=0.5):
    length = len(path)
    if length < 3:
        return path
    smoothed = []
    for i in range(length):
        prev = path[i-1]
        current = path[i]
        step = path[(i+1) % length]
        if factor == 0:
            x = current[0]
            y = current[1]
        else:
            x = round((prev[0]+current[0]/factor+step[0])/(2+1/factor),3)
            y = round((prev[1]+current[1]/factor+step[1])/(2+1/factor),3)
        smoothed.append((x,y))
    return smoothed

def sorter(data):
    if not data:
        return []
    prev_point = data[0]       
    optimized = []        # 6. Make an empty list that can store coordinates defined as `optimized` and add the point (0,0) to the 0th index.
    copy = data.copy()                
    while len(copy) != 0:                           # 10. Repeat steps 7 through 9 until `copy` has no more values in it.
        next = next_point(copy, prev_point)         # 9. Set `i` to equal `x` and set `j` to equal `y`
        copy.remove(next)                           # 8. Remove the point `store` from `copy`, and append `store` to `optimized`
        optimized.append(next)
        prev_point = next
    return split(optimized)                    # 11. Return the list `optimized`


def next_point(copy, check):
    store = (0,0)
    min = 1e18
    for point in copy:                          #  7. For every point in `copy`, call it `point`:
        dis = distance(point, check)            #   * A. Find Distance of `point` and (`i`,`j`)
        if dis < min:                           #   * B. If Distance of `point` and (`i`,`j`) is less than `min`,
            min = dis                           #      * i. set `min` to the value of Distance for point and (`i`,`j`)
            store = point
    return store                                #     * ii. Set `x` to the x-value of `point` and `y` to the y-value of `point` 



def distance(p,q):
    return math.dist(p,q)
    # 1. Define a function "Distance" which takes 2 variables: `p` & `q`, where `p` and `q` are points in the 2-D cartesian plane and retruns their distance


def main():
    print(find_path(two_separate_shapes_coords))

if __name__ == "__main__":
    main()
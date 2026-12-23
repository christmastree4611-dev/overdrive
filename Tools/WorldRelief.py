"""Sample Mapzen Terrarium around Mount Tamalpais for the fictional island's ridge detail.

Run with the same environment as Survey.py. The file is one byte per 20 m vertex.
The sampling rectangle is not intended to georeference the fictional island.
"""
from Survey import root, height
import numpy as np


def smooth(field, distance):
    for axis in (0, 1):
        kernel = np.arange(-distance, distance+1)
        weight = np.exp(-(kernel / (.5 * distance))**2 / 2)
        weight /= weight.sum()
        field = np.apply_along_axis(lambda v: np.convolve(
            np.pad(v, distance, mode='reflect'), weight, mode='valid'), axis, field)
    return field


if __name__ == '__main__':
    data = np.array([[height(-122.622 + i*20/87900., 37.935 - j*20/110990.)
                      for i in range(661)] for j in range(421)])
    # Retain spurs and gullies at two scales. Keep the designed silhouette,
    # shoreline, ski runs, obstacle courses and road elevations independent.
    ridges = data - smooth(data, 20)
    spurs = data - smooth(data, 6)
    field = np.clip(np.rint(128.+1.34*ridges+2.6*spurs), 0, 255).astype('u1')
    assert data.max() > 500 and field.std() > 15
    print('Sampled elevations', data.min(), data.max(), 'm, relief sigma', field.std())
    field.tofile(root/'Content/Data/RidgeDetail.bin')

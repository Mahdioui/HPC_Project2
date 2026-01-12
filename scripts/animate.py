import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import glob
import os
import re
from matplotlib.colors import ListedColormap, BoundaryNorm

# Configuration
DATA_PATTERN = "output_step_*.bin"
CONFIG_FILE = "config/dashboard.conf" # Try dashboard config first

def load_config():
    width, height = 200, 200 # Defaults
    
    # Try dashboard config first
    cfile = CONFIG_FILE if os.path.exists(CONFIG_FILE) else "config/default.conf"
    
    if os.path.exists(cfile):
        with open(cfile, 'r') as f:
            for line in f:
                if "WIDTH" in line: width = int(line.split("=")[1])
                if "HEIGHT" in line: height = int(line.split("=")[1])
    return width, height

def read_step(filename, width, height):
    try:
        data = np.fromfile(filename, dtype=np.float64)
        if data.size == width * height:
            return data.reshape((height, width))
    except:
        pass
    return np.zeros((height, width))

def get_step_number(filename):
    match = re.search(r'output_step_(\d+).bin', filename)
    if match:
        return int(match.group(1))
    return -1

def main():
    files = sorted(glob.glob(DATA_PATTERN), key=get_step_number)
    if not files:
        print("No output files found.")
        return

    width, height = load_config()
    print(f"Grid: {width}x{height}, Steps: {len(files)}")

    fig, ax = plt.subplots(figsize=(10, 8))
    
    # Map: 0=S(White), 1=E(Yellow), 2=I(Red), 3=R(Green), 4=D(Black)
    cmap = ListedColormap(['whitesmoke', 'gold', 'red', 'forestgreen', 'black'])
    bounds = [-0.5, 0.5, 1.5, 2.5, 3.5, 4.5]
    norm = BoundaryNorm(bounds, cmap.N)
    
    first_frame = read_step(files[0], width, height)
    im = ax.imshow(first_frame, cmap=cmap, norm=norm, animated=True)
    cbar = plt.colorbar(im, ax=ax, ticks=[0, 1, 2, 3, 4])
    cbar.ax.set_yticklabels(['Susceptible', 'Exposed', 'Infected', 'Recovered', 'Dead'])
    
    title = ax.set_title("Step 0")
    
    def update(frame_idx):
        data = read_step(files[frame_idx], width, height)
        im.set_array(data)
        title.set_text(f"Step {get_step_number(files[frame_idx])}")
        return im, title

    ani = animation.FuncAnimation(fig, update, frames=len(files), interval=50, blit=True)
    
    print("Saving animation.mp4...")
    try:
        ani.save('simulation.mp4', writer='ffmpeg', fps=15)
        print("Saved.")
    except:
        print("FFmpeg not found, showing plot.")
        plt.show()

if __name__ == "__main__":
    main()

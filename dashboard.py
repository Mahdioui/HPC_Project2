import streamlit as st
import subprocess
import os
import glob
import numpy as np
import matplotlib.pyplot as plt

# Configuration
CONFIG_FILE = "config/dashboard.conf"
EXECUTABLE = "epidemic_sim"
OUTPUT_PATTERN = "output_step_*.bin"

st.set_page_config(page_title="🦠 Epidemic Simulation (SEIRD)", layout="wide")

def run_simulation(width, height, beta, gamma, mu, incubation, steps):
    os.makedirs("config", exist_ok=True)
    
    with open(CONFIG_FILE, "w") as f:
        f.write(f"WIDTH={width}\n")
        f.write(f"HEIGHT={height}\n")
        f.write(f"STEPS={steps}\n")
        f.write(f"TRANSMISSION_RATE={beta}\n")
        f.write(f"RECOVERY_RATE={gamma}\n")
        f.write(f"MORTALITY_RATE={mu}\n")
        f.write(f"INCUBATION_RATE={incubation}\n")

    # Clean old outputs
    for f in glob.glob(OUTPUT_PATTERN):
        os.remove(f)

    # Command construction (WSL-aware)
    mpirun_path = "/home/salma/miniconda3/bin/mpirun"
    mpirun_cmd = f"{mpirun_path} -np 4 ./{EXECUTABLE} {CONFIG_FILE}"
    
    if os.name == 'nt':
        cmd = ["wsl", "bash", "-c", f"export PATH=\"/home/salma/miniconda3/bin:$PATH\" && {mpirun_cmd}"]
    else:
        cmd = ["mpirun", "-np", "4", f"./{EXECUTABLE}", CONFIG_FILE]
    
    with st.spinner('Simulating Epidemic...'):
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode != 0:
            st.error(f"Simulation failed:\n{result.stderr}")
            st.text(result.stdout)
        else:
            st.success("Simulation completed!")

def load_data(step, width, height):
    filename = f"output_step_{step:03d}.bin"
    if os.path.exists(filename):
        try:
            data = np.fromfile(filename, dtype=np.float64)
            if data.size == width * height:
                return data.reshape((height, width))
        except:
            return None
    return None

# --- UI ---

st.title("🦠 HPC Epidemic Simulation (SEIRD)")
st.caption("Susceptible | Exposed | Infected | Recovered | Dead")

with st.sidebar:
    st.header("Parameters")
    
    beta = st.slider("Transmission Rate (Beta)", 0.0, 1.0, 0.6, help="Prob S -> E")
    incubation = st.slider("Incubation Rate (1/Days)", 0.05, 1.0, 0.2, help="Prob E -> I (0.2 = ~5 days)")
    gamma = st.slider("Recovery Rate (Gamma)", 0.0, 1.0, 0.1, help="Prob I -> R")
    mu = st.slider("Mortality Rate (Mu)", 0.0, 1.0, 0.01, help="Prob I -> D")
    
    st.divider()
    grid_size = st.slider("Grid Size", 20, 500, 200)
    steps = st.number_input("Steps", 50, 2000, 300)
    
    if st.button("Run Simulation", type="primary"):
        run_simulation(grid_size, grid_size, beta, gamma, mu, incubation, steps)

# Visualization
files = sorted(glob.glob(OUTPUT_PATTERN))
if files:
    
    # 1. State Distribution Over Time (Pre-calc for charts)
    # We could do this dynamically but it's faster to verify completion first
    
    latest_file = files[-1]
    total_steps = len(files)
    
    step_slider = st.slider("Time Step", 0, total_steps-1, 0)
    
    data = load_data(step_slider, grid_size, grid_size)
    
    if data is not None:
        # Metrics
        # States: 0=S, 1=E, 2=I, 3=R, 4=D
        s = np.sum(data == 0)
        e = np.sum(data == 1)
        i = np.sum(data == 2)
        r = np.sum(data == 3)
        d = np.sum(data == 4)
        total = data.size
        
        c1, c2, c3, c4, c5 = st.columns(5)
        c1.metric("Susceptible", f"{s} ({s/total:.1%})")
        c2.metric("Exposed", f"{e} ({e/total:.1%})")
        c3.metric("Infected", f"{i} ({i/total:.1%})")
        c4.metric("Recovered", f"{r} ({r/total:.1%})")
        c5.metric("Dead", f"{d} ({d/total:.1%})")
        
        # Grid Vis
        # Map to RGB
        # S (0) -> White [255, 255, 255]
        # E (1) -> Yellow [255, 255, 0]
        # I (2) -> Red [255, 0, 0]
        # R (3) -> Green [0, 255, 0]
        # D (4) -> Black [0, 0, 0]
        
        color_map = np.zeros((grid_size, grid_size, 3), dtype=np.uint8)
        
        # Vectorized color mapping
        # Default black
        
        # S - White
        mask = (data == 0)
        color_map[mask] = [240, 240, 240]
        # E - Yellow/Orange
        mask = (data == 1)
        color_map[mask] = [255, 200, 0]
        # I - Red
        mask = (data == 2)
        color_map[mask] = [220, 20, 20]
        # R - Green
        mask = (data == 3)
        color_map[mask] = [50, 180, 50]
        # D - Black
        mask = (data == 4)
        color_map[mask] = [20, 20, 20]
        
        st.image(color_map, caption=f"Epidemic Spread - Step {step_slider}", use_container_width=True)
        
    else:
        st.error("Error reading data file.")

else:
    st.info("Run simulation to start.")

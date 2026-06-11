import pandas as pd
import matplotlib.pyplot as plt


def extract_metadata(filename):
    t1, t2 = 0, 0
    with open(filename, 'r') as f:
        for line in f:
            if line.startswith("# T1="):
                t1 = float(line.split("=")[1].strip())
            elif line.startswith("# T2="):
                t2 = float(line.split("=")[1].strip())
            elif not line.startswith("#"):
                break # Ferdig med kommentarer
    return t1, t2

csv_filename = "strompris_simulering.csv"

try:
    T1, T2 = extract_metadata(csv_filename)
    # comment#  gjør at pandas ignorerer linjene som starter med #
    df = pd.read_csv(csv_filename, comment="#")
except FileNotFoundError:
    print(f"Feil: Fant ikke '{csv_filename}'. Kjør C++ programmet ditt først!")
    exit()


time_years = df["Hour"] / 8760.0


plt.figure(figsize=(11, 5.5))
plt.rcParams['axes.edgecolor'] = '#cccccc'
plt.rcParams['axes.linewidth'] = 0.8


plt.plot(time_years, df["Total_Price"], color="#4a90e2", alpha=0.4, linewidth=0.8, label="Simulert Spotpris ($S_t$)")
plt.plot(time_years, df["Expected_Price_P"], color="#e056fd", linewidth=2, label="Analytisk Forventning $E[S_t]$")
plt.plot(time_years, df["Seasonal"], color="#2c3e50", linestyle="--", linewidth=1.5, label=r"Sesongtrend $\Lambda(t)$")


plt.axvspan(T1, T2, color='#f1c40f', alpha=0.12, label=f"Leveringsvindu [{T1}, {T2}]")


plt.title("Spotprismodell ", fontsize=13, fontweight='bold', color='#2c3e50', pad=15)
plt.xlabel("Tid (År)", fontsize=11, color='#2c3e50')
plt.ylabel("Pris (EUR/MWh)", fontsize=11, color='#2c3e50')
plt.xlim(0, 1.0)
plt.grid(True, linestyle=":", alpha=0.6, color="#bdc3c7")
plt.legend(loc="upper right", frameon=True, facecolor="white", edgecolor="#e2e8f0")

plt.tight_layout()
plt.show()
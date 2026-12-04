import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
import math

def complexPlot(dataF):
    fig, ax = plt.subplots()

    xf = dataF.x
    yf = dataF.y

    ax.plot(xf,yf)
    plt.grid()
    plt.xlabel("x")
    plt.ylabel("y")
    plt.savefig("plotComplex.png")
    plt.show()

def magPlot(dataF):
    fig, ax = plt.subplots()

    yf = np.sqrt(dataF.x**2 + dataF.y**2)
    xf = np.linspace(0, 500, len(yf))

    ax.plot(xf,yf)
    plt.grid()
    plt.xlabel("Freq")
    plt.ylabel("Magnitude")
    plt.savefig("plot.png")
    plt.show()


df = pd.read_csv("./coords.csv")
complexPlot(df)
magPlot(df)



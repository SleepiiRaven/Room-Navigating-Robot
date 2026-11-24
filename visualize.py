import matplotlib.pyplot as plt
import numpy as np
import os

def main():
    time_array = []
    heading_array = []
    heading_goal_array = []

    with open("log.txt", 'r') as file:
        i = 0
        for line in file:
            i += 1
            if i % 3 != 0:
                continue
            else:
                for kvpair in line.split(" "):
                    key = kvpair.split("=")[0]
                    value = kvpair.split("=")[1]

                    if (key == "t_ms"):
                        time_array.append(value)
                    elif (key == "heading"):
                        heading_array.append(value)
                    elif (key == "goal"):
                        heading_goal_array.append(value)

    #plot both time series
    plt.plot(time_array, heading_array, label='heading', linewidth=3)
    plt.plot(time_array, heading_goal_array, color='red', label='goal', linewidth=3)

    #add title and axis labels
    plt.title('Heading vs Time')
    plt.xlabel('Time (S)')
    plt.ylabel('Heading (Degrees)')

    plt.show()

main()
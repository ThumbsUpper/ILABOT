                        ___ _        _    ____   ___ _____ 
                       |_ _| |      / \  | __ ) / _ \_   _|
                        | || |     / _ \ |  _ \| | | || |  
                        | || |___ / ___ \| |_) | |_| || |  
                       |___|_____/_/   \_\____/ \___/ |_|  
###                    A Faster Video Object Detection Algorithm

ILABOT (I Looked A Bunch Of Times) aims to be a video object detection algorithm specifically designed for projects requiring high framerate cameras, such as photography, sports, highway speeding cameras, or any project where accuracy is just as important as seeing exactly when a fast-moving object enters and exits the frame. The project is an early work in progress, and is not complete yet.

The project is mainly written in **C** and uses placeholders, such as **current.bmp** and **prev.bmp**, rather than actual video files. The project will not work if the directory that **main** is in does not have **imgSrc/current.bmp** and **imgSrc/prev.bmp**. I do not yet have a full build available, so to run, you must download the code and compile it yourself. A full build is coming in the future.


**EXAMPLE 1:** 
USAGE: ilabot [EDGE DETECTION (y/N)] [LOOP]
This example runs the check, performing canny edge detection if specified, [LOOP] number of times. It then exports the results to **differenceOutput.ppm**, **edgeDetectedOuput.ppm**, and **timeOutput.csv**.

[![screenshot of example 1 running](https://github.com/user-attachments/assets/9e01671e-2ab7-4f54-8715-fd4f020dc401)](https://github.com/ThumbsUpper/ILABOT/tree/main/src/example.c)
*Example 1 running*

**EXAMPLE 2:**
USAGE: ilabot
This example opens a window and displays the output of the algorithm on each frame. It also displays metrics such as the current test number and how long the test took to run. When the window is closed, it exports the most recent results to **differenceOutput.ppm** and **edgeDetectedOutput.ppm**.

[![screenshot of example 2 running](https://github.com/user-attachments/assets/1cf16a51-2290-48e1-a8f7-1ee20beb63cd)](https://github.com/ThumbsUpper/ILABOT/tree/main/src/example2.c)
*Example 2 running*

\# 🧠 Memory Allocator Simulator



A desktop application developed in \*\*C++\*\* using the \*\*Qt Framework\*\* that simulates dynamic memory allocation using multiple allocation strategies. The application provides a graphical interface for visualizing memory usage, allocation, and deallocation in real time.



\---



\## 📖 Overview



Memory management is a fundamental concept in Operating Systems. This project demonstrates how different memory allocation algorithms affect memory utilization and fragmentation by allowing users to allocate and free memory blocks through an interactive graphical interface.



The simulator supports multiple allocation strategies and visually displays the current state of memory after each operation.



\---



\## ✨ Features



\- Interactive Qt-based graphical user interface

\- Allocate and free memory blocks

\- Visual representation of allocated and free memory

\- Compare different allocation algorithms

\- Real-time memory updates

\- Simple and user-friendly interface



\---



\## 🧩 Allocation Algorithms



The application implements the following memory allocation strategies:



\- \*\*First Fit\*\*

&#x20; - Allocates memory in the first available block large enough to satisfy the request.



\- \*\*Best Fit\*\*

&#x20; - Allocates memory in the smallest available block that can accommodate the request, helping reduce wasted space.



\- \*\*Worst Fit\*\*

&#x20; - Allocates memory in the largest available free block, leaving larger remaining partitions for future allocations.



These algorithms allow users to observe how different strategies influence memory fragmentation and utilization.



\---



\## 🛠️ Technologies Used



\- C++

\- Qt 6

\- Qt Widgets

\- Qt Creator



\---



\## 📁 Project Structure



```

MemoryAllocator/

├── main.cpp

├── mainwindow.cpp

├── mainwindow.h

├── memory\_manager.h

├── MemoryAllocator.pro

├── styles/

├── platforms/

├── Memory Management.pdf

└── README.md

```



\---



\## 🚀 Getting Started



\### Prerequisites



\- Qt Creator

\- Qt 6.x

\- C++17 compatible compiler



\### Installation



Clone the repository:



```bash

git clone https://github.com/yourusername/MemoryAllocator.git

```



Open the project in \*\*Qt Creator\*\* using:



```

MemoryAllocator.pro

```



Build and run the application.



\---



\## 📷 Application



The application allows users to:



\- Select an allocation algorithm

\- Allocate memory blocks of different sizes

\- Free allocated memory

\- Observe memory fragmentation

\- Compare the behavior of different allocation strategies



\---



\## 📚 Concepts Demonstrated



\- Dynamic Memory Allocation

\- Memory Deallocation

\- First Fit Algorithm

\- Best Fit Algorithm

\- Worst Fit Algorithm

\- External Fragmentation

\- Memory Utilization

\- Operating Systems Memory Management



\---



\## 📄 Documentation



The repository includes the project report:



```

Memory Management.pdf

```



which explains the project design, algorithms, implementation details, and experimental results.



\---



\## 🔮 Future Improvements



\- Next Fit allocation algorithm

\- Buddy System allocator

\- Memory compaction

\- Paging simulation

\- Segmentation simulation

\- Allocation statistics and performance charts

\- Support for variable memory sizes



\---



\## 👨‍💻 Author



Developed as an academic Operating Systems project to demonstrate dynamic memory allocation algorithms and memory management techniques using C++ and Qt.



\---



\## 📜 License



This project is intended for educational purposes.


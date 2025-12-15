# Secure-process-scheduler

## Lightweight Secure Process Scheduler for Resource-Constrained Systems

C Language | Operating Systems | Security-Aware Scheduling
Role: System Designer, Simulator Developer & Research Author

Designed a trust-aware extension of the Round Robin scheduling algorithm to protect resource-constrained systems from CPU and memory abuse by untrusted processes.

### Built a complete C-based scheduling simulator implementing:

Standard Round Robin (baseline)

Secure-Round Robin (proposed model)


### Introduced three core security mechanisms:

Trusted vs Untrusted process classification

CPU share limiting for untrusted processes

Memory usage threshold enforcement


### Implemented:

Process burst modeling

Gantt chart generation

Completion time, waiting time, and turnaround time computation


### Conducted experiments under:

Balanced workloads

CPU attack scenarios

Memory pressure scenarios

Realistic mixed workloads


### Achieved:

Up to 50% reduction in waiting time under attack scenarios

Increase in trusted CPU share from ~30% to ~65%

Improved system responsiveness and stability under heavy load


### Documented the complete work as a research-style paper with:

System and threat models

Algorithm design

Experimental setup

Quantitative performance evaluation

Limitations & future scope



Outcome: Demonstrated that lightweight security at scheduler level can significantly improve system reliability without introducing heavy overhead.

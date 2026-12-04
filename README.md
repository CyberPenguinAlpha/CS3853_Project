# CS 3853 - Virtual Memory & Cache Simulator

## Team 12

### Overview

The purpose of this project is to attain a better understanding of how virtual memory and caches work together within the internal operations of a CPU. The program simulates virtual memory and a Level 1 cache for a 32-bit CPU by processing trace files and mapping virtual addresses to physical memory.

The simulator can be configured through command-line arguments that give the user the ability to test different cache sizes, block sizes, associativities, replacement policies, and physical memory sizes. The outputs of these simulations can help users understand and compare different cache and physical memory configurations by analyzing cache hit and miss rates, cycles per instruction (CPI), implementation cost, and unused cache space. These comparisons allow users to better ascertain which configurations provide the best balance between performance and cost based on the customer's needs and budget.

### Milestone 1 - Input Parameters and Calculated Values

The objective of Milestone 1 was to build the basic functionality for the virtual memory and cache simulator. This involved accepting command-line arguments and using them to perform the initial cache and physical memory calculations. We decided to store the input parameters in a single structure called `SimConfig` so that each milestone could easily access the same configuration values. We also implemented input validation to prevent users from entering configurations that fall outside the project requirements. The simulator uses these parameters to calculate the following values:

- Total number of cache blocks and rows
- Tag and index sizes
- Cache overhead size
- Implementation memory size and cost
- Number of physical pages
- Number of pages reserved for the operating system
- Page table entry size
- Total RAM required for the page tables

### Milestone 2 - Virtual Memory Simulation

For Milestone 2, we built upon the cache and physical memory calculations completed in Milestone 1 by implementing the virtual memory portion of the simulator.

The simulator processes memory accesses from up to three trace files, with each trace file representing a separate process with its own page table. We decided to use arrays instead of linked lists because they allowed us to directly access page table entries using their virtual page numbers.

When a virtual page is accessed, the simulator checks whether it is already mapped to a physical page. If no mapping exists, the simulator attempts to assign it a free physical page. If no free pages remain, a page fault occurs and an existing physical page is reassigned using Round Robin replacement.

The simulator also switches between processes based on the configured instruction time slice and frees their physical pages once they finish executing.

### Milestone 3 - Cache Simulation

For Milestone 3, we built upon our existing virtual memory implementation by adding the cache portion of the simulator. We modified our previous implementation to return the assigned physical page number so that we could calculate the physical address needed to access the cache.

We used an array of cache blocks, with each block keeping track of its tag, whether it is valid, and whether it has previously been populated. We implemented both Round Robin and Random replacement policies to meet the experiment requirements provided by the instructor.

One of the biggest challenges was handling memory accesses that required more than one cache block. We addressed this by determining which cache blocks were needed for each memory access and processing them individually. We also implemented cache invalidation whenever a physical page was reassigned or freed to prevent incorrect cache hits.

Throughout the simulation, the program tracks cache hits and misses, calculates CPI, and determines how much cache space was never used. These results allow us to compare different cache configurations and determine whether their performance justifies their implementation cost.

### Testing and Validation

Throughout the development of our simulator, we compared our results against those of the instructor-provided executable to verify the accuracy of our implementation. We also performed regression testing to ensure that the functionality added in each milestone did not negatively affect the functionality of previous milestones.

Following the instructor's Experiment Guidelines, we automated our simulations to test different cache configurations across all five provided analysis trace files. We also conducted additional experiments to better understand how physical memory availability and instruction time slices affect page faults and overall performance.

### Experimental Results

We conducted 600 cache simulations and 24 physical memory simulations using both our simulator and the instructor-provided executable, resulting in a combined total of 1,248 simulations. When comparing the results, we found that all comparisons involving total cache hits, total cache misses, and CPI fell within a 5% margin of difference.

Based on our experimental results, we recommend the following configurations:

- Cache Size: 64 KB
- Block Size: 16 bytes
- Associativity: 16-way
- Replacement Policy: Round Robin
- Physical Memory: 512 MB

Our recommended cache configuration achieved an average hit rate of 96.86% and an average CPI of 4.484 at an implementation cost of $5.04 per chip, with only 0.55% of the cache remaining unused on average.

Our physical memory experiments also demonstrated that 512 MB was sufficient to eliminate page faults across all tested instruction time slices, even when 99% of physical memory was reserved for the operating system.

One of our biggest takeaways from these experiments was that larger cache sizes and higher cache hit rates do not necessarily justify their additional implementation costs or guarantee better overall performance. Our recommendations were therefore based on finding a balance between performance, cost, and memory utilization.

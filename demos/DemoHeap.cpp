// Demo de heaps: la misma suite para MinHeap y MaxHeap.

#include "Demos.h"
#include "Suites.h"
#include "../containers/containers/Heap.h"

void DemoHeap() {
    HeapSuite<MinHeap<TX>>("MinHeap", "minheap.txt");
    HeapSuite<MaxHeap<TX>>("MaxHeap", "maxheap.txt");
}

import time


class LinkedListNode:
	# Stores one child process index.
	def __init__(self, data, next_node=None):
		self.data = data
		self.next = next_node


class PCB:
	# Only the two required fields for Version 1.
	def __init__(self):
		self.parent = -1
		self.children = None


# Maximum number of PCBs in the system.
MAX_PCBS = 100000
pcb_table = [PCB() for _ in range(MAX_PCBS)]
pcb_used = [False] * MAX_PCBS


class PCBv2:
	# Version 2 uses parent/first-child/sibling pointers.
	def __init__(self):
		self.parent = -1
		self.first_child = -1
		self.younger_sibling = -1
		self.older_sibling = -1


pcb_table_v2 = [PCBv2() for _ in range(MAX_PCBS)]
pcb_used_v2 = [False] * MAX_PCBS


def start():
	# Reset every slot.
	for i in range(MAX_PCBS):
		pcb_table[i].parent = -1
		pcb_table[i].children = None
		pcb_used[i] = False

	# Only process 0 exists at startup.
	pcb_used[0] = True
	pcb_table[0].parent = -1


def free_pcb(index):
	# Mark this PCB slot as unused.
	pcb_used[index] = False
	pcb_table[index].parent = -1
	pcb_table[index].children = None


def destroy_subtree(p):
	# Recursively destroy all descendants of p, then free p.
	cur = pcb_table[p].children
	while cur is not None:
		child = cur.data
		next_node = cur.next
		destroy_subtree(child)
		cur = next_node

	pcb_table[p].children = None
	free_pcb(p)


def create(p):
	# Parent must be valid and exist.
	if p < 0 or p >= MAX_PCBS or not pcb_used[p]:
		return -1

	# Find a free PCB index.
	q = -1
	for i in range(MAX_PCBS):
		if not pcb_used[i]:
			pcb_used[i] = True
			q = i
			break

	if q == -1:
		return -1

	# Initialize child PCB.
	pcb_table[q].parent = p
	pcb_table[q].children = None

	# Append q to p's child linked list.
	node = LinkedListNode(q)
	if pcb_table[p].children is None:
		pcb_table[p].children = node
	else:
		cur = pcb_table[p].children
		while cur.next is not None:
			cur = cur.next
		cur.next = node

	return q


def destroy(p):
	# Destroy all descendants of p (but not p itself).
	if p < 0 or p >= MAX_PCBS or not pcb_used[p]:
		return

	cur = pcb_table[p].children
	while cur is not None:
		child = cur.data
		next_node = cur.next
		destroy_subtree(child)
		cur = next_node

	pcb_table[p].children = None


def find_child_linear(p, target_child):
	# Linear lookup through p's child list.
	if p < 0 or p >= MAX_PCBS or not pcb_used[p]:
		return False

	cur = pcb_table[p].children
	while cur is not None:
		if cur.data == target_child:
			return True
		cur = cur.next
	return False


def run_v1_once(items_per_run):
	# Time one full start/create/destroy cycle.
	t0 = time.perf_counter()

	start()
	for _ in range(items_per_run):
		if create(0) == -1:
			break
	destroy(0)

	t1 = time.perf_counter()
	return (t1 - t0) * 1000.0  # milliseconds


def start_v2():
	# Reset every slot.
	for i in range(MAX_PCBS):
		pcb_table_v2[i].parent = -1
		pcb_table_v2[i].first_child = -1
		pcb_table_v2[i].younger_sibling = -1
		pcb_table_v2[i].older_sibling = -1
		pcb_used_v2[i] = False

	# Only process 0 exists at startup.
	pcb_used_v2[0] = True
	pcb_table_v2[0].parent = -1


def free_pcb_v2(index):
	pcb_used_v2[index] = False
	pcb_table_v2[index].parent = -1
	pcb_table_v2[index].first_child = -1
	pcb_table_v2[index].younger_sibling = -1
	pcb_table_v2[index].older_sibling = -1


def create_v2(p):
	if p < 0 or p >= MAX_PCBS or not pcb_used_v2[p]:
		return -1

	q = -1
	for i in range(MAX_PCBS):
		if not pcb_used_v2[i]:
			pcb_used_v2[i] = True
			q = i
			break

	if q == -1:
		return -1

	pcb_table_v2[q].parent = p
	pcb_table_v2[q].first_child = -1
	pcb_table_v2[q].younger_sibling = -1
	pcb_table_v2[q].older_sibling = -1

	if pcb_table_v2[p].first_child == -1:
		pcb_table_v2[p].first_child = q
	else:
		cur = pcb_table_v2[p].first_child
		while pcb_table_v2[cur].younger_sibling != -1:
			cur = pcb_table_v2[cur].younger_sibling
		pcb_table_v2[cur].younger_sibling = q
		pcb_table_v2[q].older_sibling = cur

	return q


def destroy_subtree_v2(p):
	child = pcb_table_v2[p].first_child
	while child != -1:
		next_child = pcb_table_v2[child].younger_sibling
		destroy_subtree_v2(child)
		child = next_child

	free_pcb_v2(p)


def destroy_v2(p):
	if p < 0 or p >= MAX_PCBS or not pcb_used_v2[p]:
		return

	child = pcb_table_v2[p].first_child
	while child != -1:
		next_child = pcb_table_v2[child].younger_sibling
		destroy_subtree_v2(child)
		child = next_child

	pcb_table_v2[p].first_child = -1


def run_v2_once(items_per_run):
	t0 = time.perf_counter()

	start_v2()
	for _ in range(items_per_run):
		if create_v2(0) == -1:
			break
	destroy_v2(0)

	t1 = time.perf_counter()
	return (t1 - t0) * 1000.0  # milliseconds



# Run both versions with 1000 creates, repeated for stability.
items_per_run = 1000
total_v1 = 0.0
total_v2 = 0.0
runs = 5

for _ in range(runs):
	total_v1 += run_v1_once(items_per_run)
	total_v2 += run_v2_once(items_per_run)

print(f"Version 1 ms for {runs} runs of {items_per_run}: {total_v1:.4f}")
print(f"Version 2 ms for {runs} runs of {items_per_run}: {total_v2:.4f}")
if total_v2 > 0:
	print(f"How many times faster is V2 compared to V1 (V1/V2): {total_v1 / total_v2:.4f}")



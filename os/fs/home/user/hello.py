# Python on RealOS: a small, native subset interpreter
print("Hello from Python on RealOS!")

for i in range(1, 6):
    print("Number", i, "square", i * i)

def add(a, b):
    return a + b

print("add(2, 3) =", add(2, 3))

nums = [3, 1, 4, 1, 5]
print("sum =", sum(nums), "max =", max(nums))

total = 0
n = 1
while n <= 5:
    total += n
    n += 1
print("while loop total =", total)

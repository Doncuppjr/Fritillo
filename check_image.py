from pathlib import Path
import csv
Import("env")

def check_partition(source,target,env):
    with open(env.subst("$PROJECT_DIR/dice.csv")) as f:
        slot=next(row for row in csv.reader(f) if row[0]=="app0")
    capacity=int(slot[4],0)
    size=Path(str(target[0])).stat().st_size
    print("Packaged image %d bytes, %d bytes free" % (size,capacity-size))
    if size>capacity:
        raise RuntimeError("Packaged image exceeds app0 and would overwrite the speech model")

env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin",check_partition)
env.AddPreAction("upload",lambda source,target,env: check_partition([], [env.subst("$BUILD_DIR/${PROGNAME}.bin")],env))

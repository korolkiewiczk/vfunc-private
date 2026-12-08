"""Print the pinned (or explicitly overridden) DOSBox-X executable path."""
from run import resolve_dosbox

if __name__ == '__main__': print(resolve_dosbox())

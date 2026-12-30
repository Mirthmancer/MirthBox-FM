"""Emit a deterministic simulated performance, with no microphone or audio file."""


def cc(key, value):
    return f"midi BD {key:02X} {value:02X}"


def performance():
    yield "wait 800"
    # Built-in study I has a section marker at 52 seconds.
    yield "tap GLO"
    yield "turn SELECT 9"
    yield "wait 100"
    yield "tap ARP"
    yield "wait 100"
    yield "expect count 1"
    for timing in range(3):
        for mode in range(3):
            yield cc(13, timing)
            yield "wait 100"
            yield cc(60, 0)
            yield "wait 1200"
            yield cc(60, 3 + mode)
            yield "wait 2000"
            yield f"expect phase {mode+1}"
            yield cc(60, 6)
            yield "wait 160"
            yield f"expect time {(1,3,52)[timing]}"
            yield "expect phase 0"
            yield cc(60, 1)
            yield "wait 100"
    # Session 4 is stale. A dropped feed before the gap cannot invite a reply.
    yield cc(64, 5)
    yield cc(65, 4)
    yield cc(61, 80)
    yield "wait 100"
    yield "expect connected 0"
    yield cc(65, 5)
    yield cc(61, 60)
    yield "wait 120"
    yield "expect voice 60"
    yield "wait 450"
    yield "expect connected 0"
    yield "expect armed 0"


if __name__ == "__main__":
    print("\n".join(performance()))

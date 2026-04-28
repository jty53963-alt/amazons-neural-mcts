import torch
import torch.nn as nn
import joblib
import numpy as np

class ValueNet(nn.Module):
    def __init__(self):
        super().__init__()
        self.net = nn.Sequential(
            nn.Linear(7, 32),
            nn.ReLU(),
            nn.Linear(32, 16),
            nn.ReLU(),
            nn.Linear(16, 1),
            nn.Tanh()
        )

    def forward(self, x):
        return self.net(x)

model = ValueNet()
model.load_state_dict(torch.load("value_net.pth", map_location="cpu"))
model.eval()

scaler = joblib.load("scaler.pkl")

with open("score_scale.txt", "r") as f:
    score_scale = float(f.read().strip())

state = model.state_dict()

def format_array(name, arr):
    arr = np.array(arr)
    flat = arr.flatten()
    s = f"double {name}[{len(flat)}] = {{\n    "
    s += ", ".join([f"{x:.10f}" for x in flat])
    s += "\n};\n\n"
    return s

with open("value_net_weights.h", "w", encoding="utf-8") as f:
    f.write("#ifndef VALUE_NET_WEIGHTS_H\n")
    f.write("#define VALUE_NET_WEIGHTS_H\n\n")

    f.write("// StandardScaler mean and scale\n")
    f.write(format_array("NN_MEAN", scaler.mean_))
    f.write(format_array("NN_SCALE", scaler.scale_))

    f.write(f"double SCORE_SCALE = {score_scale:.10f};\n\n")

    # Linear(7, 32)
    f.write(format_array("W1", state["net.0.weight"].numpy()))
    f.write(format_array("B1", state["net.0.bias"].numpy()))

    # Linear(32, 16)
    f.write(format_array("W2", state["net.2.weight"].numpy()))
    f.write(format_array("B2", state["net.2.bias"].numpy()))

    # Linear(16, 1)
    f.write(format_array("W3", state["net.4.weight"].numpy()))
    f.write(format_array("B3", state["net.4.bias"].numpy()))

    f.write("#endif\n")

print("已导出 value_net_weights.h")
import pandas as pd
import torch
import torch.nn as nn
from torch.utils.data import TensorDataset, DataLoader
from sklearn.model_selection import train_test_split
from sklearn.preprocessing import StandardScaler
import joblib
import numpy as np

# 1. 读取 C++ 导出的特征数据
df = pd.read_csv("amazons_features.csv")

# 2. 清洗异常值
df = df.dropna()
df = df.replace([np.inf, -np.inf], 0)

# 3. 输入特征和标签
features = ["round", "color", "t1", "t2", "p1", "p2", "dm"]
X = df[features].values.astype(np.float32)

# 第一版先用原始启发式 score 作为弱监督标签
y = df["score"].values.astype(np.float32).reshape(-1, 1)

# 4. 标签归一化到 [-1, 1] 附近
score_scale = np.max(np.abs(y)) + 1e-6
y = y / score_scale

# 5. 输入特征标准化
scaler = StandardScaler()
X = scaler.fit_transform(X).astype(np.float32)

# 6. 划分训练集和测试集
X_train, X_test, y_train, y_test = train_test_split(
    X, y, test_size=0.2, random_state=42
)

X_train = torch.tensor(X_train, dtype=torch.float32)
y_train = torch.tensor(y_train, dtype=torch.float32)
X_test = torch.tensor(X_test, dtype=torch.float32)
y_test = torch.tensor(y_test, dtype=torch.float32)

train_loader = DataLoader(
    TensorDataset(X_train, y_train),
    batch_size=64,
    shuffle=True
)

# 7. 定义轻量级价值网络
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
criterion = nn.MSELoss()
optimizer = torch.optim.Adam(model.parameters(), lr=1e-3)

# 8. 训练
for epoch in range(200):
    model.train()
    total_loss = 0.0

    for bx, by in train_loader:
        pred = model(bx)
        loss = criterion(pred, by)

        optimizer.zero_grad()
        loss.backward()
        optimizer.step()

        total_loss += loss.item()

    if (epoch + 1) % 20 == 0:
        model.eval()
        with torch.no_grad():
            test_pred = model(X_test)
            test_loss = criterion(test_pred, y_test).item()

        print(f"Epoch {epoch + 1:03d} | train_loss={total_loss:.6f} | test_loss={test_loss:.6f}")

# 9. 保存模型、标准化器和标签缩放系数
torch.save(model.state_dict(), "value_net.pth")
joblib.dump(scaler, "scaler.pkl")

with open("score_scale.txt", "w") as f:
    f.write(str(float(score_scale)))

print("训练完成")
print("已保存：value_net.pth, scaler.pkl, score_scale.txt")
print("数据量：", len(df))
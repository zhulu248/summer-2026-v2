"""
EECS 445 - Introduction to Machine Learning
Fall 2024 - Project 2
Target CNN
    Constructs a pytorch model for a convolutional neural network
    Usage: from model.target import target
"""
import torch
import torch.nn as nn
import torch.nn.functional as F
from math import sqrt
from utils import config 


class Target(nn.Module):
    def __init__(self):
        super().__init__()

        ## TODO: define each layer
        self.conv1 = nn.Conv2d(in_channels=3, out_channels=16, kernel_size=5, stride=2, padding=2)
        self.pool = nn.MaxPool2d(kernel_size=2, stride=2)
        self.conv2 = nn.Conv2d(in_channels=16, out_channels=64, kernel_size=5, stride=2, padding=2)
        self.conv3 = nn.Conv2d(in_channels=64, out_channels=8, kernel_size=5, stride=2, padding=2)
        self.fc_1 = nn.Linear(in_features=32, out_features=2, bias=True)

        self.init_weights()

    def init_weights(self):
        torch.manual_seed(42)

        for conv in [self.conv1, self.conv2, self.conv3]:
            ## TODO: initialize the parameters for the convolutional layers
            nn.init.zeros_(conv.bias)
            nn.init.normal_(conv.weight, mean=0, std=sqrt(1/(5*5*conv.in_channels)))
            
        
        ## TODO: initialize the parameters for [self.fc1]
        nn.init.zeros_(self.fc_1.bias)
        nn.init.normal_(self.fc_1.weight, mean=0, std=sqrt(1/self.fc_1.in_features))


    def forward(self, x):
        N, C, H, W = x.shape

        # Hint: printing out x.shape after each layer could be helpful!
        ## TODO: forward pass
        # (Update!) Need to add the non-linear activation functions after each convolutional layer
        
        #First Convolutional Layer
        x = self.conv1(x)
        x = F.relu(x)
        #print(x.shape)
        #First Pooling Layer
        x = self.pool(x)
        #print(x.shape)
        #Second Convolutional Layer
        x = self.conv2(x)
        x = F.relu(x)
        #print(x.shape)
        #Second Pooling Layer
        x = self.pool(x)
        #print(x.shape)
        #Third Convolutional Layer
        x = self.conv3(x)
        x = F.relu(x)
        #print(x.shape)
        #First Fully Connected Layer
        x = torch.flatten(x, start_dim=1, end_dim=3)
        #print(x.shape)
        x = self.fc_1(x)
        #print(x.shape)

        return x
        

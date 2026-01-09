import torch
import torch.nn as nn
import torch.nn.functional as F
from math import sqrt
from utils import config 

# Define your model here
class Challenge(nn.Module):
    def __init__(self):
        super().__init__()

        
        # Original
        self.conv1 = nn.Conv2d(in_channels=3, out_channels=16, kernel_size=5, stride=2, padding=2)

        self.pool = nn.AvgPool2d(kernel_size=2, stride=2)
        self.conv2 = nn.Conv2d(in_channels=16, out_channels=64, kernel_size=5, stride=2, padding=2)
        self.conv3 = nn.Conv2d(in_channels=64, out_channels=8, kernel_size=5, stride=2, padding=2)

        
        self.fc_1 = nn.Linear(in_features=32, out_features=8, bias=True)
        self.fc_2 = nn.Linear(in_features=8, out_features=2, bias = True)
        
        

        self.init_weights()

    def init_weights(self):
        torch.manual_seed(42)

        #for conv in [self.conv1, self.conv2, self.conv3]:
            ## TODO: initialize the parameters for the convolutional layers
            #nn.init.zeros_(conv.bias)
            #nn.init.normal_(conv.weight, mean=0, std=sqrt(1/(5*5*conv.in_channels)))
        for conv in [self.conv1, self.conv2, self.conv3]:
            ## TODO: initialize the parameters for the convolutional layers
            nn.init.zeros_(conv.bias)
            nn.init.normal_(conv.weight, mean=0, std=sqrt(1/(5*5*conv.in_channels)))
        
        ## TODO: initialize the parameters for [self.fc1]
        nn.init.zeros_(self.fc_1.bias)
        nn.init.normal_(self.fc_1.weight, mean=0, std=sqrt(1/self.fc_1.in_features))
        #nn.init.zeros_(self.fc_2.bias)
        #nn.init.normal_(self.fc_2.weight, mean=0, std=sqrt(1/self.fc_1.in_features))


    def forward(self, x):
        N, C, H, W = x.shape

        # Hint: printing out x.shape after each layer could be helpful!
        ## TODO: forward pass
        # (Update!) Need to add the non-linear activation functions after each convolutional layer
        
        #First Convolutional Layer
        x = self.conv1(x)
        x = F.relu(x)
        
        #First Pooling Layer
        x = self.pool(x)
        
        #Second Convolutional Layer
        x = self.conv2(x)
        x = F.relu(x)
        
        #Second Pooling Layer
        x = self.pool(x)
        
        #Third Convolutional Layer
        x = self.conv3(x)
        x = F.relu(x)


        #First Fully Connected Layer
        x = torch.flatten(x, start_dim=1, end_dim=3)
        

        x = self.fc_1(x)
        x = F.relu(x)
        x = self.fc_2(x)



        return x
        

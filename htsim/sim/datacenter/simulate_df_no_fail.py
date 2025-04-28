import os
import time
import datetime
import subprocess
import shutil
import pandas as pd


def extract_metrics():
    df = pd.read_csv("./output_metrics/flowsInfo.csv")    
    max_time = df["fctNs"].max()
    avg_time = df["fctNs"].mean()
    traffic_end = df["endTimeNs"].max()
    df = pd.read_csv("./output_metrics/packetInfo.csv")
    return [max_time, avg_time, traffic_end, df["newPkts"][0], df["rtxPkts"][0], df["ackPkts"][0]]


def clear_metrics():
    output_metrics_dir = "./output_metrics"
    if os.path.exists(output_metrics_dir):
        for file in os.listdir(output_metrics_dir):
            file_path = f"{output_metrics_dir}/{file}"
            if os.path.isfile(file_path):
                os.remove(file_path)


def move_metrics(dst):
    src = './output_metrics/flowsInfo.csv'
    shutil.move(src, dst)


if __name__ == '__main__':
    p, a, h = (4, 8, 4)
    topo = f"p{p}a{a}h{h}"
    input_dir = f"experiments/df/{topo}"
    output_dir = f"experiments_output/df/{topo}/no_fail"
    for experiment_file in os.listdir(input_dir):
        cc = "SMARTT_ECN" 
        experiment_name = experiment_file.split(".")[0]    
        output_experiment_dir = f"./{output_dir}/{experiment_name}"
        if not os.path.exists(output_experiment_dir):
            os.makedirs(output_experiment_dir) 
        data = [] 
        for routing in ["MINIMAL", "VALIANT", "UGAL_L"]:              
            start = time.time() * 1000.0
            program_command = [
                "./htsim_uec_df",
                "-basepath", f"./topologies/dragonfly/{topo}",
                "-tm", f"./{input_dir}/{experiment_file}",
                "-p", f"{p}",
                "-routing", routing,
                "-CC", cc
            ]
            subprocess.run(program_command, check=True)
            end = time.time() * 1000.0
            metrics = extract_metrics()
            data.append({
                "p": p,
                "a": a,
                "h": h,
                "routing": routing,
                "runtime": end - start,                
                "max_FCT": metrics[0],
                "avg_FCT": metrics[1],
                "traffic_end": metrics[2],
                "new": metrics[3],
                "rtx": metrics[4],
                "ack": metrics[5]
            })            
            move_metrics(f"{output_experiment_dir}/{experiment_name}_{routing}_flows.csv")
            clear_metrics()
            df = pd.DataFrame(data)
            df.to_csv(f"{output_experiment_dir}/{experiment_name}_summary.csv", index=False)

        routing = "SOURCE"
        weight_scaling_list = [0, 0, 3, 3, 3, 0, 3]
        lb_list = ["ECMP", "OPS", "OPS", "FLICR", "FLOW_V1", "FLOW_V2", "FLOW_V2"]
        lb_names_list = ["ECMP", "OPS_U", "OPS_W", "FLICR", "FLOW_V1", "FLOW_V2_U", "FLOW_V2_W"]
        for weight_scaling, lb, lb_name in zip(weight_scaling_list, lb_list, lb_names_list):  
            start = time.time() * 1000.0
            program_command = [
                "./htsim_uec_df",
                "-basepath", f"./topologies/dragonfly/{topo}",
                "-tm", f"./{input_dir}/{experiment_file}",
                "-p", f"{p}",
                "-routing", routing,
                "-CC", cc,
                "-LB", lb,
                "-flow-explore-threshold", "44",
                "-flow-ecn-threshold", "8",
                "-flow-weight-scaling", f"{weight_scaling}",
                "-flow-sort-insert", "1",
                "-flow-small-flows-bias", "1",
                "-flow-small-flows-threshold", f"{2**19}",
                "-flow-small-flows-weight", "100.0"
            ]
            subprocess.run(program_command, check=True)
            end = time.time() * 1000.0
            metrics = extract_metrics()
            data.append({
                "p": p,
                "a": a,
                "h": h,
                "routing": f"{routing}_{lb_name}",
                "runtime": end - start,                
                "max_FCT": metrics[0],
                "avg_FCT": metrics[1],
                "traffic_end": metrics[2],
                "new": metrics[3],
                "rtx": metrics[4],
                "ack": metrics[5]
            })
            move_metrics(f"{output_experiment_dir}/{experiment_name}_{routing}_{lb_name}_flows.csv")
            clear_metrics()
            df = pd.DataFrame(data)
            df.to_csv(f"{output_experiment_dir}/{experiment_name}_summary.csv", index=False)

        # routing = "SOURCE"
        # weight_scaling_list = [3, 0, 3]
        # lb_list = ["FLOW_V1", "FLOW_V2", "FLOW_V2"]
        # lb_names_list = ["FLOW_V1", "FLOW_V2_U", "FLOW_V2_W"]
        # for weight_scaling, lb, lb_name in zip(weight_scaling_list, lb_list, lb_names_list):  
        #     start = time.time() * 1000.0
        #     program_command = [
        #         "./htsim_uec_df",
        #         "-basepath", f"./topologies/dragonfly/{topo}",
        #         "-tm", f"./{input_dir}/{experiment_file}",
        #         "-p", f"{p}",
        #         "-routing", routing,
        #         "-CC", cc,
        #         "-LB", lb,
        #         "-flow-explore-threshold", "44",
        #         "-flow-ecn-threshold", "8",
        #         "-flow-weight-scaling", f"{weight_scaling}",
        #         "-flow-sort-insert", "1",
        #         "-flow-small-flows-bias", "1",
        #         "-flow-small-flows-threshold", f"{2**18}",
        #         "-flow-small-flows-weight", "100.0"
        #     ]
        #     subprocess.run(program_command, check=True)
        #     end = time.time() * 1000.0
        #     metrics = extract_metrics()
        #     data.append({
        #         "p": p,
        #         "a": a,
        #         "h": h,
        #         "routing": f"{routing}_{lb_name}",
        #         "runtime": end - start,                
        #         "max_FCT": metrics[0],
        #         "avg_FCT": metrics[1],
        #         "traffic_end": metrics[2],
        #         "new": metrics[3],
        #         "rtx": metrics[4],
        #         "ack": metrics[5]
        #     })
        #     move_metrics(f"{output_experiment_dir}/{experiment_name}_{routing}_{lb_name}_flows.csv")
        #     clear_metrics()
        #     df = pd.DataFrame(data)
        #     df.to_csv(f"{output_experiment_dir}/{experiment_name}_summary.csv", index=False)


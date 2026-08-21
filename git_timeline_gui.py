import os
import sys
import subprocess
import tempfile
import tkinter as tk
from tkinter import ttk, messagebox

# Locate WinMerge executable path
def find_winmerge():
    possible_paths = [
        r"C:\Program Files\WinMerge\WinMergeU.exe",
        r"C:\Program Files (x86)\WinMerge\WinMergeU.exe",
        "WinMergeU.exe"
    ]
    for path in possible_paths:
        if os.path.exists(path) or shutil_which(path):
            return path
    return None

def shutil_which(cmd):
    import shutil
    return shutil.which(cmd)

class GitTimelineApp:
    def __init__(self, root):
        self.root = root
        self.root.title("Git Project Timeline & WinMerge Diff Tool")
        self.root.geometry("900x600")

        self.repo_dir = r"D:\dsp-audio-project"
        self.winmerge_path = find_winmerge()

        if not self.winmerge_path:
            messagebox.showwarning("WinMerge Not Found", 
                "WinMergeU.exe was not found in standard paths. Please ensure WinMerge is installed.")

        # Create Layout Panes
        paned = ttk.PanedWindow(root, orient=tk.VERTICAL)
        paned.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)

        # --- Top Frame: Commit Timeline ---
        top_frame = ttk.LabelFrame(paned, text=" Git Commit Timeline (Select a Commit) ")
        paned.add(top_frame, weight=1)

        self.commit_tree = ttk.Treeview(top_frame, columns=("Hash", "Subject", "Author", "Date"), show="headings")
        self.commit_tree.heading("Hash", text="Commit")
        self.commit_tree.heading("Subject", text="Message")
        self.commit_tree.heading("Author", text="Author")
        self.commit_tree.heading("Date", text="Date")

        self.commit_tree.column("Hash", width=90, anchor="center")
        self.commit_tree.column("Subject", width=400)
        self.commit_tree.column("Author", width=150)
        self.commit_tree.column("Date", width=180)

        commit_scroll = ttk.Scrollbar(top_frame, orient="vertical", command=self.commit_tree.yview)
        self.commit_tree.configure(yscrollcommand=commit_scroll.set)

        self.commit_tree.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)
        commit_scroll.pack(side=tk.RIGHT, fill=tk.Y)

        self.commit_tree.bind("<<TreeviewSelect>>", self.on_commit_select)

        # --- Bottom Frame: File Differences ---
        bottom_frame = ttk.LabelFrame(paned, text=" Changed Files vs. Current Working Tree (Double-click to WinMerge) ")
        paned.add(bottom_frame, weight=1)

        self.file_list = tk.Listbox(bottom_frame, font=("Consolas", 10))
        file_scroll = ttk.Scrollbar(bottom_frame, orient="vertical", command=self.file_list.yview)
        self.file_list.configure(yscrollcommand=file_scroll.set)

        self.file_list.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)
        file_scroll.pack(side=tk.RIGHT, fill=tk.Y)

        self.file_list.bind("<Double-Button-1>", self.open_winmerge)

        # Populate Commit Timeline
        self.load_git_timeline()

    def run_git(self, args):
        try:
            result = subprocess.run(["git"] + args, cwd=self.repo_dir, capture_output=True, text=True, check=True)
            return result.stdout.strip()
        except Exception as e:
            return ""

    def load_git_timeline(self):
        # Fetch last 50 commits
        log_output = self.run_git(["log", "-n", "50", "--pretty=format:%h|%s|%an|%cr"])
        if not log_output:
            messagebox.showerror("Git Error", "Could not read Git log history.")
            return

        for line in log_output.split("\n"):
            parts = line.split("|")
            if len(parts) == 4:
                self.commit_tree.insert("", tk.END, values=parts)

    def on_commit_select(self, event):
        selected_item = self.commit_tree.selection()
        if not selected_item:
            return

        commit_hash = self.commit_tree.item(selected_item[0])["values"][0]
        
        # Get files that differ between selected commit and current working tree
        diff_files = self.run_git(["diff", "--name-only", str(commit_hash)])
        
        self.file_list.delete(0, tk.END)
        if diff_files:
            for file_path in diff_files.split("\n"):
                if file_path.strip():
                    self.file_list.insert(tk.END, file_path.strip())
        else:
            self.file_list.insert(tk.END, "[No file differences found between this commit and working directory]")

    def open_winmerge(self, event):
        selected_index = self.file_list.curselection()
        if not selected_index:
            return

        relative_file_path = self.file_list.get(selected_index[0])
        if relative_file_path.startswith("["):
            return

        selected_item = self.commit_tree.selection()
        commit_hash = str(self.commit_tree.item(selected_item[0])["values"][0])

        # Retrieve file version at historical commit
        historical_content = self.run_git(["show", f"{commit_hash}:{relative_file_path}"])

        # Save historical content to temp file
        temp_dir = tempfile.gettempdir()
        file_name = os.path.basename(relative_file_path)
        temp_file_path = os.path.join(temp_dir, f"{commit_hash}_{file_name}")

        with open(temp_file_path, "w", encoding="utf-8", errors="ignore") as f:
            f.write(historical_content)

        current_file_path = os.path.join(self.repo_dir, relative_file_path)

        # Launch WinMerge
        winmerge_bin = self.winmerge_path or "WinMergeU.exe"
        try:
            subprocess.Popen([winmerge_bin, temp_file_path, current_file_path])
        except Exception as e:
            messagebox.showerror("Error Opening WinMerge", f"Could not launch WinMerge:\n{str(e)}")

if __name__ == "__main__":
    root = tk.Tk()
    app = GitTimelineApp(root)
    root.mainloop()
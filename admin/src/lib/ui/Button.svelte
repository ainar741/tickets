<script lang="ts">
  import type { Snippet } from 'svelte';
  import type { HTMLButtonAttributes } from 'svelte/elements';

  interface props extends HTMLButtonAttributes {
    /** `danger-quiet`: a delete in a list; the solid `danger` is for the confirmation. */
    variant?: 'primary' | 'secondary' | 'danger' | 'danger-quiet' | 'ghost';
    busy?: boolean;
    children: Snippet;
  }
  let { variant = 'secondary', busy = false, type = 'button', disabled, children, ...rest }: props = $props();
</script>

<button {type} class="btn {variant}" disabled={disabled || busy} aria-busy={busy || undefined} {...rest}>
  {@render children()}
</button>

<style>
  .btn {
    display: inline-flex;
    align-items: center;
    gap: 0.4rem;
    padding-block: 0.4rem;
    padding-inline: 0.9rem;
    border: 1px solid var(--border);
    border-radius: var(--radius);
    background: var(--field);
    color: var(--text);
    font-weight: 500;
    transition: background-color 120ms, border-color 120ms;
    cursor: pointer;
    white-space: nowrap;
  }
  .btn:hover:not(:disabled) {
    border-color: var(--mark);
  }
  .btn:disabled {
    opacity: 0.55;
    cursor: not-allowed;
  }
  .primary {
    background: var(--primary-fill);
    border-color: var(--border);
    font-weight: 600;
    color: var(--on-primary);
  }
  .primary:hover:not(:disabled) {
    background: var(--primary-hover);
  }
  .danger {
    background: var(--danger-fill);
    border-color: transparent;
    font-weight: 600;
    color: var(--on-danger);
  }
  .danger:hover:not(:disabled) {
    box-shadow: 0 0 0 2px var(--danger);
  }
  .danger-quiet {
    color: var(--danger);
  }
  .danger-quiet:hover:not(:disabled) {
    border-color: var(--danger);
    background: var(--danger-bg);
  }
  .ghost {
    border-color: transparent;
    background: transparent;
  }
  [aria-busy='true'] {
    cursor: progress;
  }
</style>

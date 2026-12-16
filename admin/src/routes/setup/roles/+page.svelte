<script lang="ts">
  // What each type of user may do, side by side. Nothing is edited here: a role is given to an
  // account on the Users tab, and the rules are those of permissions.ts.
  import { ABILITIES, ROLES } from '$lib/auth/permissions';
  import { t } from '$lib/i18n/index.svelte';
  import Icon from '$lib/ui/Icon.svelte';
</script>

<p class="muted">{t('roles.intro')}</p>

<table data-testid="roles-table">
  <caption class="visually-hidden">{t('setup.tab.roles')}</caption>
  <thead>
    <tr>
      <th scope="col">{t('roles.ability')}</th>
      {#each ROLES as role (role)}<th scope="col" class="role">{t(`role.${role}`)}</th>{/each}
    </tr>
  </thead>
  <tbody>
    {#each ABILITIES as a (a.id)}
      <tr data-ability={a.id}>
        <th scope="row">{t(`roles.ability.${a.id}`)}</th>
        {#each ROLES as role (role)}
          {@const access = a.access(role)}
          <td data-role={role} data-access={access ?? 'none'}>
            {#if access === 'full'}<span class="yes"><Icon name="check" />{t('settings.yes')}</span>
            {:else if access === 'view'}<span class="view"><Icon name="view" />{t('roles.view')}</span>
            {:else}<span class="muted" aria-hidden="true">—</span><span class="visually-hidden">{t('settings.no')}</span>{/if}
          </td>
        {/each}
      </tr>
    {/each}
  </tbody>
</table>

<style>
  table {
    inline-size: 100%;
    border-collapse: collapse;
  }
  th,
  td {
    padding-block: 0.5rem;
    padding-inline: 0.6rem;
    border-block-end: 1px solid var(--border);
    text-align: start;
  }
  tbody th {
    font-weight: 500;
  }
  .role,
  td {
    inline-size: 12%;
  }
  .yes,
  .view {
    display: inline-flex;
    align-items: center;
    gap: 0.35rem;
    white-space: nowrap;
  }
  .yes {
    color: var(--success);
  }
</style>
